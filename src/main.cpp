#include <Arduino.h>
#include "menu/menu_state.h"
#include "input/encoder.h"
#include "input/button.h"
#include "input/pots.h"
#include "storage/settings_store.h"
#include "display/display.h"
#include "drivers/status_led.h"
#include "drivers/speedometer.h"
#include "drivers/rpm_sensor.h"
#include "tests/servo_test.h"
#include "tests/esc_test.h"
#include "drivers/esc_output.h"
#include "tests/stepper_test.h"
#include "drivers/stepper_output.h"
#include "tests/pwm_test.h"
#include "drivers/pwm_output.h"
#include "tests/settings_menu.h"
#include "drivers/ota_manager.h"

static const char* kMainMenuLabels[5] = {"Servo", "ESC", "Stepper", "PWM", "Settings"};
static const bool kHasRunning[5] = {true, true, true, true, false};

MenuStateMachine menu;
Encoder encoder;
Button button;
Pots pots;
Display display;
StatusLed statusLed;
SettingsStore settingsStore;
ServoTest servoTest;
EscTest escTest;
EscOutput escOutput;
StepperTest stepperTest;
StepperOutput stepperOutput;
PwmTest pwmTest;
PwmOutput pwmOutput;
Speedometer speedo(1, 4); // real defaults applied by settingsMenu.begin() below
RpmSensor rpmSensor;
SettingsMenu settingsMenu;
OtaManager otaManager;

static int8_t rawDeltaToDetents(int8_t rawDelta) {
  static int16_t accumulator = 0;
  static constexpr int16_t kCountsPerDetent = 4;
  accumulator += rawDelta;
  int8_t detents = static_cast<int8_t>(accumulator / kCountsPerDetent);
  accumulator -= detents * kCountsPerDetent;
  return detents;
}

void setup() {
  Serial.begin(115200);
  settingsStore.begin();
  encoder.begin(25, 26, false);
  button.begin(27);
  pots.begin();
  statusLed.begin(2);
  display.begin();
  servoTest.begin(&settingsStore, &pots, &speedo);
  escOutput.begin(13);
  escTest.begin(&settingsStore, &pots, &speedo, &escOutput);
  stepperOutput.begin(17, 18);
  stepperTest.begin(&settingsStore, &pots, &speedo, &stepperOutput);
  pwmOutput.begin(23);
  pwmTest.begin(&settingsStore, &pots, &speedo, &pwmOutput);
  rpmSensor.begin(4, &speedo);
  otaManager.begin();
  settingsMenu.begin(&settingsStore, &pots, &encoder, &speedo, &otaManager, &escTest, &stepperTest, &pwmTest); // applies pot/encoder/speedo/OTA/fine-range settings live
}

void loop() {
  uint32_t now = millis();

  static bool otaLocked = false;
  if (otaLocked) {
    // Entering the OTA screen hands the device over completely: no menu,
    // button, encoder, or pot handling runs again until either a
    // successful OTA reboots the device or the user power-cycles it. This
    // guarantees ArduinoOTA.handle() runs every single loop() iteration
    // with nothing else competing for CPU time — confirmed on hardware
    // that even a few blocking analogRead() calls competing for loop()
    // time could delay handle() enough to trigger RECEIVE_ERROR
    // mid-transfer.
    otaManager.tick();
    static OtaState lastOtaState = static_cast<OtaState>(0xFF);
    if (otaManager.state() != lastOtaState) {
      lastOtaState = otaManager.state();
      char lines[2][21];
      uint8_t lineCount = 0;
      settingsMenu.getOtaLines(lines, 2, &lineCount);
      const char* linePtrs[2] = {lines[0], lines[1]};
      display.renderLines("OTA", linePtrs, lineCount);
    }
    return;
  }

  pots.update();
  otaManager.tick();

  bool waitForDouble = (menu.state() == ScreenState::MainMenu ||
                         menu.state() == ScreenState::Running);
  ClickGesture g = button.update(now, waitForDouble);

  int8_t delta = rawDeltaToDetents(encoder.takeDelta());

  bool isServo = menu.activeTest() == TestId::Servo;
  bool isEsc = menu.activeTest() == TestId::Esc;
  bool isStepper = menu.activeTest() == TestId::Stepper;
  bool isPwm = menu.activeTest() == TestId::Pwm;
  bool isSettings = menu.activeTest() == TestId::Settings;
  uint8_t configRowCount = isServo    ? servoTest.configRowCount()
                          : isEsc     ? escTest.configRowCount()
                          : isStepper ? stepperTest.configRowCount()
                          : isPwm     ? pwmTest.configRowCount()
                          : isSettings ? settingsMenu.configRowCount()
                                       : 1;
  uint8_t backRowIndex = isServo    ? servoTest.backRowIndex()
                        : isEsc     ? escTest.backRowIndex()
                        : isStepper ? stepperTest.backRowIndex()
                        : isPwm     ? pwmTest.backRowIndex()
                        : isSettings ? settingsMenu.backRowIndex()
                                     : 0;
  uint8_t autoTestRowIndex = isServo ? servoTest.autoTestRowIndex()
                            : isEsc  ? escTest.autoTestRowIndex()
                            : isStepper ? stepperTest.autoTestRowIndex()
                            : isPwm ? pwmTest.autoTestRowIndex()
                                     : 0xFF; // Settings has no Auto Test row

  ScreenState prevState = menu.state();
  TestId activeTestBeforeClick = menu.activeTest();

  if (delta != 0) {
    if (menu.state() == ScreenState::MainMenu) {
      menu.rotate(delta, 5);
    } else if (menu.state() == ScreenState::ConfigList) {
      menu.rotate(delta, configRowCount);
    } else if (menu.state() == ScreenState::ConfigEdit && isServo) {
      servoTest.editRotate(menu.cursor(), delta);
    } else if (menu.state() == ScreenState::ConfigEdit && isEsc) {
      escTest.editRotate(menu.cursor(), delta);
    } else if (menu.state() == ScreenState::ConfigEdit && isStepper) {
      stepperTest.editRotate(menu.cursor(), delta);
    } else if (menu.state() == ScreenState::ConfigEdit && isPwm) {
      pwmTest.editRotate(menu.cursor(), delta);
    } else if (menu.state() == ScreenState::ConfigEdit && isSettings) {
      settingsMenu.editRotate(menu.cursor(), delta);
    } else if (menu.state() == ScreenState::Running && isStepper) {
      // Encoder rotation while on Stepper's Running screen sets direction
      // instead of navigating a menu — this state previously did nothing
      // with encoder input at all (design doc §3), so this is a new
      // dispatch case, not a change to any existing behavior.
      stepperTest.handleDirectionRotate(delta);
    } else if (menu.state() == ScreenState::Running && isPwm) {
      // Encoder rotation while on PWM's Running screen sets frequency
      // live, replacing Pot3 (removed after Pot3's raw ADC noise, scaled
      // across the wide 1Hz-1,000,000Hz range, produced visible jitter
      // near the high end) — same pattern as Stepper's direction control
      // above.
      pwmTest.handleFrequencyRotate(delta);
    }
  }

  bool hasRunning = (menu.state() == ScreenState::MainMenu)
      ? kHasRunning[menu.cursor()]
      : kHasRunning[static_cast<uint8_t>(menu.activeTest())];

  bool wasConfigList = menu.state() == ScreenState::ConfigList;
  uint8_t cursorBeforeClick = menu.cursor();

  menu.handleClick(g, hasRunning, backRowIndex, autoTestRowIndex);

  bool isServoAfterClick = menu.activeTest() == TestId::Servo;
  bool isEscAfterClick = menu.activeTest() == TestId::Esc;
  bool isStepperAfterClick = menu.activeTest() == TestId::Stepper;
  bool isPwmAfterClick = menu.activeTest() == TestId::Pwm;
  bool isSettingsAfterClick = menu.activeTest() == TestId::Settings;

  if (prevState == ScreenState::MainMenu && menu.activeTest() != activeTestBeforeClick) {
    // Switching to a different test from MainMenu force-stops the
    // previous test's Auto Test if it was left running — closes a
    // state-hygiene gap found while designing PWM Test: no test's detach
    // path was ever told to stop when the user switches away via
    // MainMenu, only when re-entering/exiting Running or toggling Auto
    // Test directly. Applies to all four tests uniformly, not just PWM
    // (design doc §6).
    switch (activeTestBeforeClick) {
      case TestId::Servo:
        if (servoTest.autoTestRunning()) servoTest.toggleAutoTest(now);
        break;
      case TestId::Esc:
        if (escTest.autoTestRunning()) escTest.toggleAutoTest(now);
        break;
      case TestId::Stepper:
        if (stepperTest.autoTestRunning()) stepperTest.toggleAutoTest(now);
        break;
      case TestId::Pwm:
        if (pwmTest.autoTestRunning()) pwmTest.toggleAutoTest(now);
        break;
      default:
        break; // Settings has no Auto Test concept
    }
  }

  if (wasConfigList && menu.consumeAutoTestToggle()) {
    if (isServoAfterClick && cursorBeforeClick == servoTest.autoTestRowIndex()) {
      servoTest.toggleAutoTest(now);
    } else if (isEscAfterClick && cursorBeforeClick == escTest.autoTestRowIndex()) {
      escTest.toggleAutoTest(now);
    } else if (isStepperAfterClick && cursorBeforeClick == stepperTest.autoTestRowIndex()) {
      stepperTest.toggleAutoTest(now);
    } else if (isPwmAfterClick && cursorBeforeClick == pwmTest.autoTestRowIndex()) {
      pwmTest.toggleAutoTest(now);
    }
  }

  if (prevState == ScreenState::ConfigEdit && menu.state() == ScreenState::ConfigList) {
    if (isServoAfterClick) servoTest.editCommit(cursorBeforeClick);
    if (isEscAfterClick) escTest.editCommit(cursorBeforeClick);
    if (isStepperAfterClick) stepperTest.editCommit(cursorBeforeClick);
    if (isPwmAfterClick) pwmTest.editCommit(cursorBeforeClick);
    if (isSettingsAfterClick) settingsMenu.editCommit(cursorBeforeClick);
  }
  if (prevState == ScreenState::ConfigList && menu.state() == ScreenState::ConfigEdit && isSettingsAfterClick) {
    settingsMenu.onEnterEditRow(menu.cursor());
    if (menu.cursor() == settingsMenu.otaRowIndex()) {
      otaLocked = true; // one-way: see the check at the top of loop()
    }
  }

  if (menu.state() == ScreenState::Running && prevState != ScreenState::Running) {
    if (isServoAfterClick) servoTest.onEnterRunning(now);
    if (isEscAfterClick) escTest.onEnterRunning(now);
    if (isStepperAfterClick) stepperTest.onEnterRunning(now);
    if (isPwmAfterClick) pwmTest.onEnterRunning(now);
  }
  if (prevState == ScreenState::Running && menu.state() != ScreenState::Running) {
    if (isServoAfterClick) servoTest.onExitRunning();
    if (isEscAfterClick) escTest.onExitRunning();
    if (isStepperAfterClick) stepperTest.onExitRunning();
    if (isPwmAfterClick) pwmTest.onExitRunning();
  }

  // Outputs stay live while Running, and also while sitting in ConfigList
  // with Auto Test active (per design §7 — Auto Test can be reached
  // directly from MainMenu without ever entering Running, and keeps
  // driving outputs while the screen stays on ConfigList).
  if (isServoAfterClick &&
      (menu.state() == ScreenState::Running ||
       (menu.state() == ScreenState::ConfigList && servoTest.autoTestRunning()))) {
    servoTest.tick(now);
  }
  if (isEscAfterClick &&
      (menu.state() == ScreenState::Running ||
       (menu.state() == ScreenState::ConfigList && escTest.autoTestRunning()))) {
    escTest.tick(now);
  }
  if (isStepperAfterClick &&
      (menu.state() == ScreenState::Running ||
       (menu.state() == ScreenState::ConfigList && stepperTest.autoTestRunning()))) {
    stepperTest.tick(now);
  }
  if (isPwmAfterClick &&
      (menu.state() == ScreenState::Running ||
       (menu.state() == ScreenState::ConfigList && pwmTest.autoTestRunning()))) {
    pwmTest.tick(now);
  }

  // The status LED must reflect whenever outputs are actually live, not just
  // when the screen is on Running. Outputs also stay live in ConfigList (see
  // above) and in ConfigEdit (tick() is skipped there, so the LEDC channel
  // silently holds its last duty cycle) whenever Auto Test is running for
  // the currently active test.
  bool activeAutoTestRunning = (isServoAfterClick && servoTest.autoTestRunning()) ||
                                (isEscAfterClick && escTest.autoTestRunning()) ||
                                (isStepperAfterClick && stepperTest.autoTestRunning()) ||
                                (isPwmAfterClick && pwmTest.autoTestRunning());
  bool outputsLive = menu.state() == ScreenState::Running ||
      ((menu.state() == ScreenState::ConfigList || menu.state() == ScreenState::ConfigEdit) &&
       activeAutoTestRunning);
  statusLed.setArmed(outputsLive);

  static ScreenState lastRendered = static_cast<ScreenState>(0xFF);
  static uint8_t lastCursor = 0xFF;
  static TestId lastTest = static_cast<TestId>(0xFF);
  static uint32_t lastDisplayRedrawMs = 0;

  // Servo/ESC/Settings screens show dynamic data (live pulse/degree/speed
  // on Running, a live-changing value on ConfigEdit, and a Start/Stop label
  // on ConfigList that can flip without the cursor moving) — so they need a
  // periodic redraw, not just an on-state-change one. Cap it to ~20Hz
  // rather than redrawing every loop() iteration. The OTA row is entered
  // via this same ConfigEdit path (rendered once below), then the top of
  // loop() takes over entirely once otaLocked is set — no periodic redraw
  // ever competes with an active transfer.
  bool isLiveTestScreen = (isServoAfterClick || isEscAfterClick || isStepperAfterClick || isPwmAfterClick || isSettingsAfterClick) &&
      (menu.state() == ScreenState::Running ||
       menu.state() == ScreenState::ConfigList ||
       menu.state() == ScreenState::ConfigEdit);
  bool timeToRedraw = isLiveTestScreen && (now - lastDisplayRedrawMs >= 50);

  if (menu.state() != lastRendered || menu.cursor() != lastCursor || menu.activeTest() != lastTest ||
      timeToRedraw) {
    lastRendered = menu.state();
    lastCursor = menu.cursor();
    lastTest = menu.activeTest();
    lastDisplayRedrawMs = now;

    switch (menu.state()) {
      case ScreenState::MainMenu:
        display.renderMainMenu("Main Menu", kMainMenuLabels, 5, menu.cursor());
        break;

      case ScreenState::Running:
        if (isServoAfterClick) {
          char lines[4][21];
          uint8_t lineCount = 0;
          servoTest.getRunningLines(lines, 4, &lineCount);
          const char* linePtrs[4] = {lines[0], lines[1], lines[2], lines[3]};
          display.renderLines("Servo", linePtrs, lineCount);
        } else if (isEscAfterClick) {
          char lines[3][21];
          uint8_t lineCount = 0;
          escTest.getRunningLines(lines, 3, &lineCount);
          const char* linePtrs[3] = {lines[0], lines[1], lines[2]};
          display.renderLines("ESC", linePtrs, lineCount);
        } else if (isStepperAfterClick) {
          char lines[3][21];
          uint8_t lineCount = 0;
          stepperTest.getRunningLines(lines, 3, &lineCount);
          const char* linePtrs[3] = {lines[0], lines[1], lines[2]};
          display.renderLines("Stepper", linePtrs, lineCount);
        } else if (isPwmAfterClick) {
          char lines[4][21];
          uint8_t lineCount = 0;
          pwmTest.getRunningLines(lines, 4, &lineCount);
          const char* linePtrs[4] = {lines[0], lines[1], lines[2], lines[3]};
          display.renderLines("PWM", linePtrs, lineCount);
        } else {
          display.renderMessage(kMainMenuLabels[static_cast<uint8_t>(menu.activeTest())], "RUNNING (no output yet)");
        }
        break;

      case ScreenState::ConfigList:
        if (isServoAfterClick) {
          char labelBufs[17][12];
          char valueBufs[17][10];
          const char* labelPtrs[17];
          const char* valuePtrs[17];
          for (uint8_t i = 0; i < servoTest.configRowCount(); i++) {
            servoTest.getConfigRow(i, labelBufs[i], sizeof(labelBufs[i]), valueBufs[i], sizeof(valueBufs[i]));
            labelPtrs[i] = labelBufs[i];
            valuePtrs[i] = valueBufs[i];
          }
          display.renderConfigList("Servo Config", labelPtrs, valuePtrs, servoTest.configRowCount(), menu.cursor());
        } else if (isEscAfterClick) {
          char labelBufs[10][12];
          char valueBufs[10][10];
          const char* labelPtrs[10];
          const char* valuePtrs[10];
          for (uint8_t i = 0; i < escTest.configRowCount(); i++) {
            escTest.getConfigRow(i, labelBufs[i], sizeof(labelBufs[i]), valueBufs[i], sizeof(valueBufs[i]));
            labelPtrs[i] = labelBufs[i];
            valuePtrs[i] = valueBufs[i];
          }
          display.renderConfigList("ESC Config", labelPtrs, valuePtrs, escTest.configRowCount(), menu.cursor());
        } else if (isStepperAfterClick) {
          char labelBufs[5][12];
          char valueBufs[5][10];
          const char* labelPtrs[5];
          const char* valuePtrs[5];
          for (uint8_t i = 0; i < stepperTest.configRowCount(); i++) {
            stepperTest.getConfigRow(i, labelBufs[i], sizeof(labelBufs[i]), valueBufs[i], sizeof(valueBufs[i]));
            labelPtrs[i] = labelBufs[i];
            valuePtrs[i] = valueBufs[i];
          }
          display.renderConfigList("Stepper Config", labelPtrs, valuePtrs, stepperTest.configRowCount(), menu.cursor());
        } else if (isPwmAfterClick) {
          char labelBufs[10][12];
          char valueBufs[10][10];
          const char* labelPtrs[10];
          const char* valuePtrs[10];
          for (uint8_t i = 0; i < pwmTest.configRowCount(); i++) {
            pwmTest.getConfigRow(i, labelBufs[i], sizeof(labelBufs[i]), valueBufs[i], sizeof(valueBufs[i]));
            labelPtrs[i] = labelBufs[i];
            valuePtrs[i] = valueBufs[i];
          }
          display.renderConfigList("PWM Config", labelPtrs, valuePtrs, pwmTest.configRowCount(), menu.cursor());
        } else if (isSettingsAfterClick) {
          char labelBufs[9][12];
          char valueBufs[9][10];
          const char* labelPtrs[9];
          const char* valuePtrs[9];
          for (uint8_t i = 0; i < settingsMenu.configRowCount(); i++) {
            settingsMenu.getConfigRow(i, labelBufs[i], sizeof(labelBufs[i]), valueBufs[i], sizeof(valueBufs[i]));
            labelPtrs[i] = labelBufs[i];
            valuePtrs[i] = valueBufs[i];
          }
          display.renderConfigList("Settings", labelPtrs, valuePtrs, settingsMenu.configRowCount(), menu.cursor());
        } else {
          display.renderMessage(kMainMenuLabels[static_cast<uint8_t>(menu.activeTest())], "Back");
        }
        break;

      case ScreenState::ConfigEdit:
        if (isServoAfterClick) {
          char label[12];
          char value[10];
          servoTest.getConfigRow(menu.cursor(), label, sizeof(label), value, sizeof(value));
          display.renderConfigEdit("Servo Edit", label, value);
        } else if (isEscAfterClick && escTest.isChoiceRow(menu.cursor())) {
          char options[8][12];
          uint8_t optionCount = 0;
          uint8_t currentIndex = 0;
          escTest.getChoiceOptions(menu.cursor(), options, 8, &optionCount, &currentIndex);
          const char* optionPtrs[8];
          for (uint8_t i = 0; i < optionCount; i++) optionPtrs[i] = options[i];
          char label[12];
          char value[10];
          escTest.getConfigRow(menu.cursor(), label, sizeof(label), value, sizeof(value));
          display.renderChoiceList(label, optionPtrs, optionCount, currentIndex);
        } else if (isEscAfterClick) {
          char label[12];
          char value[10];
          escTest.getConfigRow(menu.cursor(), label, sizeof(label), value, sizeof(value));
          display.renderConfigEdit("ESC Edit", label, value);
        } else if (isStepperAfterClick && stepperTest.isChoiceRow(menu.cursor())) {
          char options[4][12];
          uint8_t optionCount = 0;
          uint8_t currentIndex = 0;
          stepperTest.getChoiceOptions(menu.cursor(), options, 4, &optionCount, &currentIndex);
          const char* optionPtrs[4];
          for (uint8_t i = 0; i < optionCount; i++) optionPtrs[i] = options[i];
          char label[12];
          char value[10];
          stepperTest.getConfigRow(menu.cursor(), label, sizeof(label), value, sizeof(value));
          display.renderChoiceList(label, optionPtrs, optionCount, currentIndex);
        } else if (isStepperAfterClick) {
          char label[12];
          char value[10];
          stepperTest.getConfigRow(menu.cursor(), label, sizeof(label), value, sizeof(value));
          display.renderConfigEdit("Stepper Edit", label, value);
        } else if (isPwmAfterClick && pwmTest.isChoiceRow(menu.cursor())) {
          char options[4][12];
          uint8_t optionCount = 0;
          uint8_t currentIndex = 0;
          pwmTest.getChoiceOptions(menu.cursor(), options, 4, &optionCount, &currentIndex);
          const char* optionPtrs[4];
          for (uint8_t i = 0; i < optionCount; i++) optionPtrs[i] = options[i];
          char label[12];
          char value[10];
          pwmTest.getConfigRow(menu.cursor(), label, sizeof(label), value, sizeof(value));
          display.renderChoiceList(label, optionPtrs, optionCount, currentIndex);
        } else if (isPwmAfterClick) {
          char label[12];
          char value[10];
          pwmTest.getConfigRow(menu.cursor(), label, sizeof(label), value, sizeof(value));
          display.renderConfigEdit("PWM Edit", label, value);
        } else if (isSettingsAfterClick && menu.cursor() == settingsMenu.otaRowIndex()) {
          char lines[2][21];
          uint8_t lineCount = 0;
          settingsMenu.getOtaLines(lines, 2, &lineCount);
          const char* linePtrs[2] = {lines[0], lines[1]};
          display.renderLines("OTA", linePtrs, lineCount);
        } else if (isSettingsAfterClick) {
          char label[12];
          char value[10];
          char liveInfo[21];
          settingsMenu.getConfigRow(menu.cursor(), label, sizeof(label), value, sizeof(value));
          settingsMenu.getLiveInfo(menu.cursor(), liveInfo, sizeof(liveInfo));
          display.renderConfigEdit("Settings Edit", label, value, liveInfo);
        } else {
          display.renderMessage("Config Edit", "(no options yet)");
        }
        break;
    }
  }
}
