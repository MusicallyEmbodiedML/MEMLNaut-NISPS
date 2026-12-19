#pragma once

#include "../src/memllib/interface/MIDIInOut.hpp"
#include "./AudioApps/ChannelStripAudioApp.hpp"
#include "../src/memllib/hardware/memlnaut/MEMLNaut.hpp"
#include "../src/memllib/hardware/memlnaut/display/BlockSelectView.hpp"
#include "../src/memllib/audio/FocusManager.hpp"
#include "../src/memllib/audio/AudioDriver.hpp"
#include "../src/memllib/examples/InterfaceRL.hpp"
#include "../src/memllib/PicoDefs.hpp"
#include "../MachineListeningMixin.hpp"
#include "MEMLNautMode.hpp"
#include <memory>
#include <array>
#include <cstring>

// ChannelStrip: a stereo channel strip (gain, input filters, EQ, compressor) with six
// console-style voice spaces. Knob Y is a parallel dry/wet blend.

class MEMLNautModeChannelStrip {
public:
    using App = ChannelStripAudioApp<>;
    constexpr static size_t kN_InputParams = InterfaceRLBase::kMaxNNInputs;
    constexpr static size_t kDesiredSampleRate = 48000;

    // Focus groups match the sections on the Enable screen.
    static constexpr size_t kChStrip_NGroups = App::kNSections;

    App audioAppChannelStrip;
    std::array<String, App::nVoiceSpaces> voiceSpaceList;
    using InterfaceRL_t = InterfaceRL<App::kN_Params>;
    InterfaceRL_t interface;
    std::shared_ptr<InterfaceRL_t> interfacePtr;
    MachineListeningMixin mlMixin;
    std::shared_ptr<MIDIInOut> midi_interf;

    FocusManager<App::kN_Params, kChStrip_NGroups> focusManager;

    void setupInterface() {
        interface.setup(kN_InputParams, App::kN_Params, false /* no message screen */);

        // Knob Y (default: reward scaling) is the dry/wet blend.
        // Must be set before bindInterface(), which captures the override.
        interface.setRVY1Override([this](float value) {
            audioAppChannelStrip.setWetDryQueued(value);
        });

        interface.bindInterface(MEMLNAUT_INPUT_MODE, JOYSTICK_IS_4D);
        interface.setModeInfo("chstrip", "ChannelStrip");

        // The Enable screen settings are saved with each model.
        interface.setExtraSaveCallback([this]() -> std::vector<uint8_t> {
            std::vector<uint8_t> data(4);
            const uint32_t mask = audioAppChannelStrip.enableMask_;
            memcpy(data.data(), &mask, 4);
            return data;
        });
        interface.setExtraLoadCallback([this](const uint8_t* data, uint16_t size, uint16_t) {
            if (size >= 4) {
                uint32_t mask;
                memcpy(&mask, data, 4);
                audioAppChannelStrip.enableMask_ = mask & App::kSec_All;
                syncEnableView();
            }
        });

        // Focus groups. Param indices are the same in every voice space
        // (see voicespaces/ChannelStrip/basic.hpp).
        focusManager.setGroupName(0, "Gain");   // pre + post gain
        focusManager.setGroupName(1, "Filt");   // input low/high-pass
        focusManager.setGroupName(2, "EQ");     // peaks + shelves
        focusManager.setGroupName(3, "Comp");   // compressor

        constexpr uint32_t kGain = 1u << 0;
        constexpr uint32_t kFilt = 1u << 1;
        constexpr uint32_t kEQ   = 1u << 2;
        constexpr uint32_t kComp = 1u << 3;
        std::array<uint32_t, App::kN_Params> masks = {};
        masks[0]  = kGain;  masks[23] = kGain;                   // pre / post gain
        masks[7]  = kFilt;  masks[8]  = kFilt;                   // low / high-pass cutoffs
        masks[1]  = kEQ;    masks[4]  = kEQ;                     // low / high peak freqs
        masks[5]  = kEQ;    masks[6]  = kEQ;                     // shared peak Q / gain
        masks[14] = kEQ;    masks[15] = kEQ;    masks[16] = kEQ; // low shelf
        masks[17] = kEQ;    masks[18] = kEQ;    masks[19] = kEQ; // high shelf
        masks[10] = kComp;  masks[11] = kComp;                   // threshold / ratio
        masks[12] = kComp;  masks[13] = kComp;                   // attack / release
        focusManager.setParamGroups(masks);

        interface.paramTransformHook = [this](std::vector<float>& p) {
            focusManager.applyInPlace(p);
        };

        interfacePtr = make_non_owning(interface);
    }

    String getHelpTitle() {
        return "Channel Strip Mode";
    }

    __force_inline stereosample_t process(stereosample_t x) {
        return audioAppChannelStrip.Process(x);
    }

    // MIDI in only: CCs for reward etc. from a footcontroller, or as network inputs.
    void setupMIDI(std::shared_ptr<MIDIInOut> new_midi_interf) {
        midi_interf = new_midi_interf;
        midi_interf->Setup(0);
        midi_interf->SetMIDISendChannel(1);
        interface.bindMIDI(midi_interf, true);
    }

    void addViews() {
        // Mark which NN output dims are live based on the focused groups.
        auto updateActiveDims = [this]() {
            const uint32_t mask = focusManager.getSelectedMask();
            constexpr size_t N = App::kN_Params;
            std::vector<bool> active(N);
            for (size_t i = 0; i < N; i++)
                active[i] = (mask == 0) || ((focusManager.paramGroupMask[i] & mask) != 0);
            interface.setActiveDims(active);
        };
        updateActiveDims();

        // Focus — one toggle per section.
        const std::vector<String> sections{ "Gain", "Filt", "EQ", "Comp" };
        auto focusView = std::make_shared<BlockSelectView>(
            "Focus", TFT_DARKGREY, (int)kChStrip_NGroups, 68, 76, TFT_WHITE,
            sections, TFT_GREENYELLOW, 2 /* fontNum */);
        focusView->SetOnSelectCallback([this, focusView, updateActiveDims](size_t id) {
            const size_t groupIdx = id - 1;
            const uint32_t newMask = focusManager.getSelectedMask() ^ (1u << groupIdx);
            focusManager.setFocus(newMask, interface.getLastAction());
            focusView->toggleAlt(groupIdx);
            updateActiveDims();
        });
        MEMLNaut::Instance()->disp->InsertViewAfter(interface.nnOutputsGraphView, focusView);

        // Enable — one toggle per section, MEMLCelium style (highlighted = on).
        enableView_ = std::make_shared<BlockSelectView>(
            "Enable", TFT_DARKGREEN, App::kNSections, 68, 76, TFT_WHITE,
            sections, TFT_GREEN, 2);
        syncEnableView();
        enableView_->SetOnSelectCallback([this](size_t id) {
            audioAppChannelStrip.enableMask_ ^= (1u << (id - 1));
            syncEnableView();
        });
        auto enableView = enableView_;
        MEMLNaut::Instance()->disp->InsertViewAfter(focusView, enableView);

        auto voiceSpaceSelectView = std::make_shared<VoiceSpaceSelectView>("Voice Spaces");
        MEMLNaut::Instance()->disp->InsertViewAfter(enableView, voiceSpaceSelectView);
        voiceSpaceSelectView->setOptions(voiceSpaceList);  // set by core 1 on startup
        voiceSpaceSelectView->setNewVoiceCallback([this](size_t idx) {
            audioAppChannelStrip.setVoiceSpace(idx);
        });

        interface.addInputSourceView(false);  // no MIDI CC Out screen for this mode
    }

    void setupAudio(float sample_rate) {
        audioAppChannelStrip.Setup(sample_rate, interfacePtr);
        voiceSpaceList = audioAppChannelStrip.getVoiceSpaceNames();
        mlMixin.setup(interface);
    }

    __force_inline void loop() {
        audioAppChannelStrip.loop();
    }

    __force_inline void analyse(stereosample_t x) { mlMixin.analyse(x); }

    __force_inline void processAnalysisParams() { mlMixin.processAnalysisParams(); }

    AudioDriver::codec_config_t getCodecConfig() { return audioAppChannelStrip.GetDriverConfig(); }

    void loopCore0() {}

private:
    std::shared_ptr<BlockSelectView> enableView_;

    // Reflect the enable mask on the Enable tiles.
    void syncEnableView() {
        if (!enableView_) return;
        const uint32_t mask = audioAppChannelStrip.enableMask_;
        for (size_t i = 0; i < App::kNSections; i++) enableView_->setAltColour(i, (mask >> i) & 1u);
    }
};
