//machine config

#define JOYSTICK_IS_4D true  
#define MEMLNAUT_ANALOG_INPUTS 3 + (JOYSTICK_IS_4D ? 1 : 0)
#define MEMLNAUT_INPUT_MODE InterfaceRLBase::INPUT_MODES::JOYSTICK

//hardware
// #include "src/memllib/hardware/memlnaut/PSRAMManager.hpp"
#include "src/memllib/utils/perf.hpp"
#include "src/memllib/interface/MIDIInOut.hpp"
#include "src/memllib/audio/AudioDriver.hpp"
#include "src/memllib/hardware/memlnaut/MEMLNaut.hpp"
#include "src/memllib/hardware/FlashFS.hpp"
#include "hardware/structs/bus_ctrl.h"
#include <memory>
  
//sound
#include "src/memllib/audio/AudioAppBase.hpp"
#include "VUMeter.hpp"
#include "LevelsView.hpp"

//interface
#include "src/memllib/hardware/memlnaut/display/XYPadView.hpp"
#include "src/memllib/hardware/memlnaut/display/MessageView.hpp"
#include "src/memllib/hardware/memlnaut/display/VoiceSpaceSelectView.hpp"

//modes — uncomment exactly ONE to select the active mode:
// #define MODE_PAFSYNTH
// #define MODE_CHANNELSTRIP
// #define MODE_SOUNDANALYSISMIDI
// #define MODE_XIASRI
// #define MODE_BREAKOR
// #define MODE_BRAYKORE
// #define MODE_VERBFX
// #define MODE_NAUTLINEAR
// #define MODE_SAXFX
// #define MODE_CHUNKYBITS
// #define MODE_INFINIBITS
// #define MODE_BUNTY
// #define MODE_ELYSIAMORFS
// #define MODE_MEMLCELIUM
// #define MODE_MIXMASTERMEML
// #define MODE_MEMLACIIID
// #define MODE_D50
// #define MODE_TR6S   // also a preset in MODE_PARAMSITE
// #define MODE_TR8S   // also a preset in MODE_PARAMSITE
// #define MODE_ROBOOP
// #define MODE_DJFX
#define MODE_VOICEFX
// #define MODE_MOPHO   // also a preset in MODE_PARAMSITE
// #define MODE_MICROQ   // also a preset in MODE_PARAMSITE
// #define MODE_BLOFELD   // also a preset in MODE_PARAMSITE
// #define MODE_ERICA_FBANK   // also a preset in MODE_PARAMSITE
// #define MODE_STEAMPIPE   // also a preset in MODE_PARAMSITE
// #define MODE_SYNTHOSORIUM
// #define MODE_PARAMSITE

#include "modes/MEMLNautMode.hpp"
#ifdef MODE_PAFSYNTH
  #include "modes/MEMLNautModePAFSynth.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModePAFSynth
#endif
#ifdef MODE_CHANNELSTRIP
  #include "modes/MEMLNautModeChannelStrip.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModeChannelStrip
#endif
#ifdef MODE_SOUNDANALYSISMIDI
  #include "modes/MEMLNautModeSoundAnalysisMIDI.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModeSoundAnalysisMIDI
#endif
#ifdef MODE_XIASRI
  #include "modes/MEMLNautModeXIASRI.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModeXIASRI
#endif
#ifdef MODE_BREAKOR
  #include "modes/MEMLNautModeBreakOr.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModeBreakOr
#endif
#ifdef MODE_BRAYKORE
  #include "modes/MEMLNautModeBraykore.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModeBraykore
#endif
#ifdef MODE_VERBFX
  #include "modes/MEMLNautModeVerbFX.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModeVerbFX
#endif
#ifdef MODE_NAUTLINEAR
  #include "modes/MEMLNautModeNautLinear.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModeNautLinear
#endif
#ifdef MODE_SAXFX
  #include "modes/MEMLNautModeSaxFX.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModeSaxFX
#endif
#ifdef MODE_CHUNKYBITS
  #include "modes/MEMLNautModeChunkyBits.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModeChunkyBits
#endif
#ifdef MODE_INFINIBITS
  #include "modes/MEMLNautModeInfinibits.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModeInfinibits
#endif
#ifdef MODE_BUNTY
  #include "modes/MEMLNautModeBunty.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModeBunty
#endif
#ifdef MODE_ELYSIAMORFS
  #include "modes/MEMLNautModeElysiamorfs.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModeElysiamorfs
#endif
#ifdef MODE_MEMLCELIUM
  #include "modes/MEMLNautModeMEMLCelium.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModeMEMLCelium
#endif
#ifdef MODE_MIXMASTERMEML
  #include "modes/MEMLNautModeMixMasterMEML.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModeMixMasterMEML
#endif
#ifdef MODE_MEMLACIIID
  #include "modes/MEMLNautModeMEMLAciiid.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModeMEMLAciiid
#endif
#ifdef MODE_D50
  #include "modes/MEMLNautModeD50.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModeD50
#endif
#ifdef MODE_TR6S
  #include "modes/MEMLNautModeTR6S.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModeTR6S
#endif
#ifdef MODE_TR8S
  #include "modes/MEMLNautModeTR8S.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModeTR8S
#endif
#ifdef MODE_ROBOOP
  #include "modes/MEMLNautModeRoboOp.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModeRoboOp
#endif
#ifdef MODE_DJFX
  #include "modes/MEMLNautModeDJFX.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModeDJFX
#endif
#ifdef MODE_VOICEFX
  #include "modes/MEMLNautModeVoiceFX.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModeVoiceFX
#endif
#ifdef MODE_MICROQ
  #include "modes/MEMLNautModeMicroQ.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModeMicroQ
#endif
#ifdef MODE_BLOFELD
  #include "modes/MEMLNautModeBlofeld.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModeBlofeld
#endif
#ifdef MODE_MOPHO
  #include "modes/MEMLNautModeMopho.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModeMopho
#endif
#ifdef MODE_ERICA_FBANK
  #include "modes/MEMLNautModeEricaFBank.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModeEricaFBank
#endif
#ifdef MODE_STEAMPIPE
  #include "modes/MEMLNautModeSteampipe.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModeSteampipe
#endif
#ifdef MODE_SYNTHOSORIUM
  #include "modes/MEMLNautModeSynthosorium.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModeSynthosorium
#endif
#ifdef MODE_PARAMSITE
  #include "modes/MEMLNautModeParamsite.hpp"
  #define MEMLNAUT_MODE_TYPE MEMLNautModeParamsite
#endif

MEMLNAUT_MODE_TYPE AUDIO_MEM MEMLNautModeHub;

MEMLNautMode auto* AUDIO_MEM currentMode = &MEMLNautModeHub;


#define APP_SRAM __not_in_flash("app")

bool core1_separate_stack = true;

uint32_t get_rosc_entropy_seed(int bits) {
  uint32_t seed = 0;
  for (int i = 0; i < bits; ++i) {
    // Wait for a bit of time to allow jitter to accumulate
    busy_wait_us_32(5);
    // Pull LSB from ROSC rand output
    seed <<= 1;
    seed |= (rosc_hw->randombit & 1);
  }
  return seed;
}


// Global objects

std::shared_ptr<MIDIInOut> APP_SRAM midi_interf;

// Inter-core communication
volatile bool APP_SRAM core_0_ready = false;
volatile bool APP_SRAM core_1_ready = false;
volatile bool APP_SRAM serial_ready = false;
volatile bool APP_SRAM interface_ready = false;





// Add these macros near other globals
#define MEMORY_BARRIER() __sync_synchronize()
#define WRITE_VOLATILE(var, val) \
  do { \
    MEMORY_BARRIER(); \
    (var) = (val); \
    MEMORY_BARRIER(); \
  } while (0)
#define READ_VOLATILE(var) ({ MEMORY_BARRIER(); typeof(var) __temp = (var); MEMORY_BARRIER(); __temp; })


void setup() {
  AudioDriver::SetSampleRate(MEMLNAUT_MODE_TYPE::kDesiredSampleRate);
  set_sys_clock_khz(AudioDriver::GetSysClockSpeed(), true);

  // if (PSRAMManager::init()) {
  //   Serial.printf("PSRAM: %u MB @ %u MHz\n",
  //                 PSRAMManager::size() / (1024 * 1024),
  //                 PSRAMManager::psramClockMHz());
  // } else {
  //   Serial.println("PSRAM: not detected");
  // }

  bus_ctrl_hw->priority = BUSCTRL_BUS_PRIORITY_DMA_W_BITS | BUSCTRL_BUS_PRIORITY_DMA_R_BITS | BUSCTRL_BUS_PRIORITY_PROC1_BITS;

  uint32_t seed = get_rosc_entropy_seed(32);
  srand(seed);

  midi_interf = std::make_shared<MIDIInOut>();
  // Serial.println("MIDI setup complete.");

  Serial.begin(115200);
  // while (!Serial) {}
  Serial.println("Serial initialised.");
  WRITE_VOLATILE(serial_ready, true);

  // Setup board
  MEMLNaut::Initialize();
  FlashFS::begin();
  pinMode(33, OUTPUT);

  currentMode->setupInterface();

  // Setup interface with memory barrier protection
  // Saved input gain, before core 1 configures the codec (setup1).
  InputGain::load();
  WRITE_VOLATILE(interface_ready, true);
  Serial.println("Bound interface to MEMLNaut.");


  WRITE_VOLATILE(core_0_ready, true);
  while (!READ_VOLATILE(core_1_ready)) {
    MEMORY_BARRIER();
    delay(1);
  }


  currentMode->addViews();

  // Levels: VU meters + input gain, in every mode.
  MEMLNaut::Instance()->disp->AddView(std::make_shared<LevelsView>("Levels"));

  std::shared_ptr<MessageView> helpView = std::make_shared<MessageView>("Help");
  String title = currentMode->getHelpTitle();
  helpView->post(title);
  helpView->post("TA: Down: Clear replay memory");
  helpView->post("MA: Up: Randomise / Down: Jolt ");
  helpView->post("MB: Up: Positive reward");
  helpView->post("MB: Down: Negative reward");
  helpView->post("X: Learning rate");
  helpView->post("Y: Mode Specific");
  helpView->post("Z: Exploration noise");
  helpView->post("Joystick: Explore / SW: Drag sound");
  MEMLNaut::Instance()->disp->AddView(helpView);

  MEMLNaut::Instance()->addSystemInfoView();

  Serial.println("Finished initialising core 0.");
}

PERF_DECLARE(MLSTATS);

// ML inference / param cadence, mode-dependent at compile time. A mode can override by
// declaring `static constexpr uint32_t kMLInferencePeriodUs = ...;` (e.g. XIASRI uses 10000
// to thin out NN bus bursts that contend with the audio core); others default to 5000.
#include <type_traits>
template<typename, typename = void>
struct ModeMLPeriod { static constexpr uint32_t us = 5000; };
template<typename T>
struct ModeMLPeriod<T, std::void_t<decltype(T::kMLInferencePeriodUs)>> {
    static constexpr uint32_t us = T::kMLInferencePeriodUs;
};
static constexpr uint32_t ML_INFERENCE_PERIOD_US = ModeMLPeriod<MEMLNAUT_MODE_TYPE>::us;

#ifdef USE_TINYUSB
// Run TinyUSB's task only from yield() between loop() passes, never from its software
// interrupt. Adafruit TinyUSB on the RP2040/RP2350 runs tud_task() from a user IRQ after
// each USB interrupt. Loop code also calls into TinyUSB (USB MIDI writePacket, Serial
// writes) without its __usb_mutex, and both sides take TinyUSB's internal _usbd_mutex
// (a plain mutex, wait forever) in usbd_edpt_claim(). If the task IRQ lands while loop
// code holds it, the IRQ waits forever for code it preempted: core 0 deadlocks (screen
// and controls freeze). It showed up with frequent USB MIDI output; found with a
// watchdog/stall sampler on the reservoir branch. yield() runs the task under
// __usb_mutex in thread context, so nothing can preempt it on this core. The library
// keeps the IRQ number in a static, so find it: the only claimed and enabled user IRQ on
// core 0.
#include "hardware/irq.h"
static void runUsbTaskFromLoopOnly() {
  for (uint n = FIRST_USER_IRQ; n < FIRST_USER_IRQ + NUM_USER_IRQS; n++) {
    if (user_irq_is_claimed(n) && irq_is_enabled(n)) irq_set_enabled(n, false);
  }
}
#endif

void loop() {
#ifdef USE_TINYUSB
  static bool usbTaskMoved = false;
  if (!usbTaskMoved) {  // after setup: USB enumeration used the IRQ until now
    usbTaskMoved = true;
    runUsbTaskFromLoopOnly();
  }
#endif

  PERIODIC_RUN_US(
    PERF_BEGIN(MLSTATS);
    currentMode->processAnalysisParams();
    MEMLNaut::Instance()->loop();
    PERF_END(MLSTATS);
    , ML_INFERENCE_PERIOD_US)

  //show profiling stats
  PERIODIC_RUN_US(
    static size_t blip_counter = 0;
    if (blip_counter++ > 10) {
      blip_counter = 0;
      Serial.println(".");
      // Blink LED
      digitalWrite(33, HIGH);
      const float audioHeadroomMul = 1.0 / (1000000 * 48.0 / kSampleRate);
      Serial.printf("ml: %d, aud: %d, q: %f\n", PERF_GET_MEAN(MLSTATS), AUDIOLOOP_MEAN, AUDIOLOOP_MEAN * audioHeadroomMul);
    } else {
      // Un-blink LED
      digitalWrite(33, LOW);
    },
    100000)

  currentMode->loopCore0();
  if (midi_interf) midi_interf->PollUSB();   // USB MIDI (TinyUSB builds only)
}


void AUDIO_FUNC(audio_block_callback)(float in[][kBufferSize], float out[][kBufferSize], size_t n_channels, size_t n_frames) {

  for (size_t i = 0; i < n_frames; ++i) {

    stereosample_t x{
      in[0][i],
      in[1][i]
    },
      y;

    y = currentMode->process(x);

    out[0][i] = y.L;
    out[1][i] = y.R;

      // PERIODIC_RUN(
      //   Serial.printf("x: %f\n", x.L + x.R);
      //   , 100);

    currentMode->analyse(x);
  }

  // VU metering: gated internally, runs only while the VU view is on screen.
  VUMeter::processBlock(in, out, n_frames);
}


void setup1() {
  while (!READ_VOLATILE(serial_ready)) {
    MEMORY_BARRIER();
    delay(1);
  }

  while (!READ_VOLATILE(interface_ready)) {
    MEMORY_BARRIER();
    delay(1);
  }

  if (midi_interf) {
    currentMode->setupMIDI(midi_interf);
  }

  currentMode->setupAudio(AudioDriver::GetSampleRate());

  AudioDriver::SetBlockCallback(audio_block_callback);

  // Start audio driver
  {
    auto codecConfig = currentMode->getCodecConfig();
    codecConfig.line_level = InputGain::level;  // saved input gain (Levels screen)
    AudioDriver::Setup(codecConfig);
  }

  WRITE_VOLATILE(core_1_ready, true);
  while (!READ_VOLATILE(core_0_ready)) {
    MEMORY_BARRIER();
    delay(1);
  }

  Serial.println("Finished initialising core 1.");
}


void loop1() {
  // Audio app parameter processing loop
  PERIODIC_RUN_US(
    currentMode->loop();
    , ML_INFERENCE_PERIOD_US)

  PERIODIC_RUN_US(
    midi_interf->Poll();
    , 1000)
}
