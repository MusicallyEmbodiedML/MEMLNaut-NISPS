#ifndef __CHANNEL_STRIP_AUDIO_APP_HPP__
#define __CHANNEL_STRIP_AUDIO_APP_HPP__

// ChannelStrip: a stereo channel strip, each channel processed separately:
//   pre-gain (tanh drive) -> input low-pass + high-pass -> two peaking EQs, low shelf,
//   high shelf -> compressor -> post-gain (tanh drive)
// then a parallel dry/wet blend on knob Y. Six voice spaces map the network's 24
// outputs onto the strip in the style of different consoles.
//
// Each section can be turned off on the Enable screen (enableMask_, saved with the
// model). The compressor is feed-forward on the peak level, with the gain curve in the
// log domain through FastMath's inline exp2/log2, so nothing per sample runs from flash.
//
// Params (indices fixed across voice spaces, see voicespaces/ChannelStrip/basic.hpp):
//   0 pre-gain, 23 post-gain; 7/8 input low-/high-pass cutoffs; 1/4 peak frequencies,
//   5/6 shared peak Q/gain; 14-16 low shelf, 17-19 high shelf (freq, Q, gain);
//   10-13 compressor (threshold, ratio, attack, release).

#include "../../src/memllib/audio/AudioAppBase.hpp"
#include "../../src/memllib/synth/maximilian.h"
#include "../../src/memllib/synth/FastMath.hpp"
#include "../../src/memllib/interface/InterfaceBase.hpp"
#include "../../voicespaces/VoiceSpaces.hpp"
#include "../../voicespaces/ChannelStrip/basic.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>

template<size_t NPARAMS=24>
class ChannelStripAudioApp : public AudioAppBase<NPARAMS>
{
public:
    static constexpr size_t kN_Params = NPARAMS;
    static constexpr size_t nVoiceSpaces = 6;

    // Sections, in Enable-screen order (bit i = tile i). Highlighted = on.
    static constexpr uint32_t kSec_Gain = 1u << 0;   // pre + post gain
    static constexpr uint32_t kSec_Filt = 1u << 1;   // input low/high-pass
    static constexpr uint32_t kSec_EQ   = 1u << 2;   // peaks + shelves
    static constexpr uint32_t kSec_Comp = 1u << 3;   // compressor
    static constexpr uint32_t kNSections = 4;
    static constexpr uint32_t kSec_All  = (1u << kNSections) - 1;

    // Written from core 0 (Enable screen, model load); read once per sample.
    volatile uint32_t enableMask_{kSec_All};

    queue_t wetdryQueue;

    // Knob Y (repurposed from reward scaling) -> parallel dry/wet blend.
    void setWetDryQueued(float value) {
        queue_try_add(&wetdryQueue, &value);
    }

    std::array<VoiceSpace<NPARAMS>, nVoiceSpaces> voiceSpaces;
    VoiceSpaceFn<NPARAMS> currentVoiceSpace;

    std::array<String, nVoiceSpaces> getVoiceSpaceNames() {
        std::array<String, nVoiceSpaces> names;
        for (size_t i = 0; i < voiceSpaces.size(); i++) names[i] = voiceSpaces[i].name;
        return names;
    }

    void setVoiceSpace(size_t i) {
        if (i < voiceSpaces.size()) currentVoiceSpace = voiceSpaces[i].mappingFunction;
    }

    ChannelStripAudioApp() : AudioAppBase<NPARAMS>() {
        auto voiceSpaceNeve66 = [this](const std::array<float, NPARAMS>& params) {
            VOICE_SPACE_CHSTRIP_NEVE66_BODY
        };
        auto voiceSpaceSSL4K = [this](const std::array<float, NPARAMS>& params) {
            VOICE_SPACE_CHSTRIP_SSL4KGIST_BODY
        };
        auto voiceSpaceMaleVox = [this](const std::array<float, NPARAMS>& params) {
            VOICE_SPACE_CHSTRIP_MALE_VOX_BODY
        };
        auto voiceSpaceFemaleVox = [this](const std::array<float, NPARAMS>& params) {
            VOICE_SPACE_CHSTRIP_FEMALE_VOX_BODY
        };
        auto voiceSpaceSSL9K = [this](const std::array<float, NPARAMS>& params) {
            VOICE_SPACE_CHSTRIP_SSL9KINDA_BODY
        };
        auto voiceSpaceNeve80 = [this](const std::array<float, NPARAMS>& params) {
            VOICE_SPACE_CHSTRIP_NEVE_80
        };
        voiceSpaces[0] = {"WannabeNeve66", voiceSpaceNeve66};
        voiceSpaces[1] = {"SSL 4K G-ist", voiceSpaceSSL4K};
        voiceSpaces[2] = {"SSL 9K-inda", voiceSpaceSSL9K};
        voiceSpaces[3] = {"MaleVox", voiceSpaceMaleVox};
        voiceSpaces[4] = {"FemaleVox", voiceSpaceFemaleVox};
        voiceSpaces[5] = {"Neve 80", voiceSpaceNeve80};

        currentVoiceSpace = voiceSpaces[0].mappingFunction;

        queue_init(&wetdryQueue, sizeof(float), 1);
    }

    __attribute__((hot)) stereosample_t __force_inline Process(const stereosample_t x) override
    {
        const uint32_t en = enableMask_;
        float y = x[0];
        float y1 = x[1];

        if (en & kSec_Gain) {
            y  = FastMath::tanh(y  * preGain);
            y1 = FastMath::tanh(y1 * preGain);
        }
        if (en & kSec_Filt) {
            y  = inLowPass.loresChamberlain(y, inLowPassCutoff, 1.f);
            y  = inHighPass.hiresChamberlain(y, inHighPassCutoff, 1.f);
            y1 = inLowPass1.loresChamberlain(y1, inLowPassCutoff, 1.f);
            y1 = inHighPass1.hiresChamberlain(y1, inHighPassCutoff, 1.f);
        }
        if (en & kSec_EQ) {
            y = peak0.play(y);
            y = peak1.play(y);
            y = lowshelf.play(y);
            y = highshelf.play(y);

            y1 = peak0_1.play(y1);
            y1 = peak1_1.play(y1);
            y1 = lowshelf1.play(y1);
            y1 = highshelf1.play(y1);
        }
        if (en & kSec_Comp) {
            y  *= compGain(y,  compEnv_);
            y1 *= compGain(y1, compEnv1_);
        }
        if (en & kSec_Gain) {
            y  = FastMath::tanh(y  * postGain);
            y1 = FastMath::tanh(y1 * postGain);
        }

        // Parallel dry/wet blend (equal-power), driven by knob Y.
        stereosample_t ret {
            (y  * wetGain) + (x[0] * dryGain),
            (y1 * wetGain) + (x[1] * dryGain)
        };
        return ret;
    }

    void Setup(float sample_rate, std::shared_ptr<InterfaceBase> interface) override
    {
        AudioAppBase<NPARAMS>::Setup(sample_rate, interface);
        maxiSettings::sampleRate = sample_rate;
        sampleRate_ = sample_rate;
    }

    // Core 1 loop (control rate), not the audio interrupt.
    void ProcessParams(const std::array<float, NPARAMS>& params) override
    {
        {
            float v;
            if (queue_try_remove(&wetdryQueue, &v)) wetdryMix = v;
        }
        wetGain = sqrtf(wetdryMix);
        dryGain = sqrtf(1.f - wetdryMix);

        currentVoiceSpace(params);

        peak0.set(maxiBiquad::PEAK, peak0Freq, peak0Q, peak0Gain);
        peak1.set(maxiBiquad::PEAK, peak1Freq, peak1Q, peak1Gain);
        lowshelf.set(maxiBiquad::LOWSHELF, lowShelfFreq, lowShelfQ, lowShelfGain);
        highshelf.set(maxiBiquad::HIGHSHELF, highShelfFreq, highShelfQ, highShelfGain);

        peak0_1.set(maxiBiquad::PEAK, peak0Freq, peak0Q, peak0Gain);
        peak1_1.set(maxiBiquad::PEAK, peak1Freq, peak1Q, peak1Gain);
        lowshelf1.set(maxiBiquad::LOWSHELF, lowShelfFreq, lowShelfQ, lowShelfGain);
        highshelf1.set(maxiBiquad::HIGHSHELF, highShelfFreq, highShelfQ, highShelfGain);

        // Compressor: threshold in dBFS, ratio >= 1, attack/release in ms.
        const float ratio = std::max(compRatio, 1.f);
        compThr_    = powf(10.f, compThreshold * 0.05f);
        compInvThr_ = 1.f / compThr_;
        compSlope_  = 1.f / ratio - 1.f;
        compAtk_    = 1.f - expf(-1000.f / (std::max(compAttack, 0.01f) * sampleRate_));
        compRel_    = 1.f - expf(-1000.f / (std::max(compRelease, 1.f) * sampleRate_));
    }

protected:
    // Peak envelope follower and downward compression above the threshold.
    __force_inline float compGain(float s, float& env) {
        const float lvl = fabsf(s);
        env += ((lvl > env) ? compAtk_ : compRel_) * (lvl - env);
        if (env <= compThr_) return 1.f;
        return FastMath::exp2(compSlope_ * FastMath::log2(env * compInvThr_));
    }

    float sampleRate_ = 48000.f;

    float preGain = 1.f;
    float postGain = 1.f;

    // Dry/wet blend (1 = fully processed). Gains precomputed at control rate.
    float wetdryMix = 1.f;
    float wetGain = 1.f;
    float dryGain = 0.f;

    maxiFilter inHighPass, inLowPass;
    maxiFilter inHighPass1, inLowPass1;

    float inLowPassCutoff = 20000.f;
    float inHighPassCutoff = 20.f;

    // Set by the voice spaces.
    float compThreshold = 0.f;   // dBFS
    float compRatio = 1.f;
    float compAttack = 10.f;     // ms
    float compRelease = 50.f;    // ms

    float peak0Freq = 100.f;
    float peak0Q = 1.f;
    float peak0Gain = 0.f;

    float peak1Freq = 1000.f;
    float peak1Q = 1.f;
    float peak1Gain = 0.f;

    float lowShelfFreq = 100.f;
    float lowShelfQ = 1.f;
    float lowShelfGain = 0.f;

    float highShelfFreq = 8000.f;
    float highShelfQ = 1.f;
    float highShelfGain = 0.f;

    // Compressor state and coefficients (one envelope per channel).
    float compEnv_ = 0.f, compEnv1_ = 0.f;
    float compThr_ = 1.f, compInvThr_ = 1.f, compSlope_ = 0.f;
    float compAtk_ = 0.1f, compRel_ = 0.001f;

    maxiBiquad lowshelf;
    maxiBiquad peak0;
    maxiBiquad peak1;
    maxiBiquad highshelf;

    maxiBiquad lowshelf1;
    maxiBiquad peak0_1;
    maxiBiquad peak1_1;
    maxiBiquad highshelf1;
};

#endif
