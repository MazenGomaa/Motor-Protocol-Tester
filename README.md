> **Note:** This is a vibe coded project and was built by Claude Code, working iteratively with the project owner across design, implementation, review, testing, and fixes, feel free to add your own tests and verification, open issues or reuse.

# All-in-One Motor Tester

A handheld/benchtop ESP32 tool for driving and characterizing servos,
ESCs/brushed motors, steppers, and generic PWM loads — live pot/encoder
control, an OLED menu, RPM readout via an IR sensor, and per-test
auto-sweep testing. Single firmware image, no network/companion-app
scope beyond WiFi OTA updates.

Built with PlatformIO (Arduino framework), targeting a generic `esp32dev`
board.

## Features

- **Servo Test** — up to 3 independent RC servo channels, continuous or
  positional, live pot control per channel.
- **ESC Test** — PWM/Oneshot125/Oneshot42/Multishot (all via LEDC) and
  DShot150/300/600/1200 (hand-rolled RMT driver), configurable arm delay,
  throttle range.
- **Stepper Test** — 5–50,000 steps/sec across a 4-way range selector,
  encoder-rotation direction control, auto-sweep with direction reversal.
- **General PWM Test** — a raw, general-purpose PWM generator (LED
  dimming, generic motor speed control, or driving a servo/ESC by hand):
  `Duty%` or absolute-µs modes, 1Hz–1,000,000Hz frequency range with a
  configurable encoder step, live encoder-driven frequency control.
- **Settings** — pot smoothing/deadzone, coarse/fine pot range, IR
  speedometer pulses-per-rev and averaging window, encoder invert, WiFi
  OTA firmware updates, reset-to-defaults.
- Every test: live RPM via an IR speedometer sensor (when enabled), an
  auto-sweep "Auto Test" mode, and NVS-persisted configuration.

## Hardware & Pinout

| GPIO | Signal | Peripheral | Notes |
|------|--------|-----------|-------|
| 21 | I2C SDA | I2C | SSD1306 OLED |
| 22 | I2C SCL | I2C | SSD1306 OLED |
| 25 | Encoder A | GPIO ISR | also DAC1 — DAC never initialized on this pin |
| 26 | Encoder B | GPIO ISR | also DAC2 — DAC never initialized on this pin |
| 27 | Encoder Button | GPIO polled | Active-low, internal pull-up |
| 32 | Pot 1 (coarse / Servo Ch.1) | ADC1_CH4 | 12-bit |
| 33 | Pot 2 (fine / Servo Ch.2) | ADC1_CH5 | 12-bit |
| 34 | Pot 3 (Servo Ch.3 only) | ADC1_CH6 | Input-only, no internal pull |
| 13 | ESC / Brushed Out | LEDC (PWM-family) or RMT (DShot) | ESC Test only |
| 14 | Servo 1 Out | LEDC | 50Hz nominal, 500–2500µs |
| 16 | Servo 3 Out | LEDC | |
| 17 | Stepper Step Out | LEDC | 50% duty square wave, 5–50,000Hz |
| 18 | Stepper Direction Out | GPIO | High = CW, set via encoder rotation while in Stepper's Running screen |
| 19 | Servo 2 Out | LEDC | |
| 4 | RPM Sensor In | GPIO ISR | Active-low pulse, internal pull-up |
| 2 | Status LED | GPIO out | Lit whenever any test's outputs are currently live (pot-armed or auto-test-armed) |
| 23 | General PWM Test Out | LEDC | Dedicated pin — not shared with GPIO13 |

Pot1/Pot2 use a shared **coarse/fine** control scheme on every test except
Servo: Pot1 sets the value across the test's full range, Pot2 nudges a
small offset around that position (`Fine Range %` in Settings).

## Building & Flashing

Requires [PlatformIO](https://platformio.org/). Platform is pinned to
`espressif32@6.9.0` — do not bump without re-validating the hand-rolled
DShot RMT driver, which targets IDF4's legacy `driver/rmt.h` API.

```bash
# USB build + flash
pio run -e esp32dev -t upload

# Serial monitor
pio run -e esp32dev -t monitor
```

**WiFi OTA updates:** copy `src/wifi_credentials.h.example` to
`src/wifi_credentials.h` (gitignored) and fill in your network details.
On the device, navigate to `Settings → OTA` — it connects to WiFi and
displays its IP address. Then:

```bash
pio run -e esp32dev_ota -t upload --upload-port <device-ip>
```

(Or set `upload_port` in `platformio.ini`'s `esp32dev_ota` environment,
which ships with the placeholder `<device-ip>`, to the address the device
shows.) The device stays locked on the OTA screen until a
successful update reboots it, or you power-cycle it manually.

## User Manual

**Controls:** one rotary encoder (with push-button) and three
potentiometers. The encoder-button supports single-click and
double-click gestures only — no long-press.

**Navigation:**
- **Main Menu** — rotate to select a test; single-click enters that
  test's live `Running` screen; double-click skips straight to its
  `Config` list.
- **Running** — the test's outputs are live, driven by the pots (and, for
  Stepper/PWM, the encoder — see below). Single-click returns to the Main
  Menu; double-click opens the `Config` list.
- **Config List** — rotate to highlight a row, single-click a normal row
  to edit it, single-click `Back` to return to `Running`. The `Auto Test`
  row is special: single-click toggles it on/off in place without
  changing screens, and it keeps driving outputs even while you stay on
  this screen.
- **Config Edit** — rotate to change the value live (not yet saved),
  single-click to commit it to flash and return to the list.

**Servo Test:** Pot1/2/3 map directly to Servo channels 1/2/3 (no
coarse/fine here, since each pot already owns one channel). Each channel
independently configurable as positional (0–180°) or continuous
(signed speed), with its own µs range and center trim.

**ESC Test:** Pot1 (coarse) / Pot2 (fine) set throttle. The `ESC Protocol`
row cycles through PWM, Oneshot125, Oneshot42, Multishot, and
DShot150/300/600/1200 — PWM-family protocols get `PWM Frequency`/`Min
us`/`Max us` rows, DShot protocols don't (throttle is a digital code, not
a pulse width). `Arm Delay` holds minimum throttle for a configurable
period after entering `Running`, before responding to the pot (0 disables
arming).

**Stepper Test:** Pot1 (coarse) / Pot2 (fine) set steps/sec within the
selected `Range` tier (`5-500` / `500-5K` / `5K-50K` / `Full`). **Rotate
the encoder while on the `Running` screen to set direction** (right =
clockwise, left = counter-clockwise) — ignored while `Auto Test` is
running, since it reverses direction itself each sweep.

**General PWM Test:** the `Mode` row picks `Duty` (0–100% of the period)
or `Us` (absolute pulse width, servo/ESC-style) — Pot1 (coarse) / Pot2
(fine) drive whichever one is active. **Rotate the encoder while on the
`Running` screen to set frequency live**, by ± the `Enc Step` preset
(`1Hz`/`10Hz`/`100Hz`/`1000Hz`) per detent, independently of duty/us and
of `Auto Test`. `Min Freq`/`Max Freq` bound where the encoder can reach
(1Hz–1,000,000Hz). In `Us` mode, if the configured pulse width no longer
fits the current period, the pin is held cleanly high and the display
shows `Duty: 100%!`.

**Every test** (except Settings) has `Speedometer Enable` (shows live RPM
on `Running`, needs an IR sensor on GPIO4 and `Pulses Per Revolution` set
correctly in Settings) and `Auto Test Speed` + `Auto Test` (sweeps the
test's primary value between its min and max, looping).

**Settings** has no `Running` state — it's global configuration shared
across every test: `Pot Smoothing`, `Pot Deadzone`, `Fine Range %`,
`Pulses/Rev`, `Speedometer Averaging Window`, `Encoder Invert`, `OTA`
(dedicated live-status screen), and `Reset to Defaults` (double-confirm,
erases all NVS and reboots).

## Code Structure

```
/platformio.ini              build environments: esp32dev, esp32dev_ota,
                              debug, release
/src
  main.cpp                   global wiring, setup(), the main loop() —
                              owns every cross-test dispatch table
  menu/
    menu_state.h/.cpp        screen-state enum + click/rotate transition
                              table (MainMenu / Running / ConfigList /
                              ConfigEdit)
  input/
    encoder.h/.cpp           quadrature ISR, direction invert
    button.h/.cpp            debounce + single/double-click gesture FSM
    pots.h/.cpp               ADC read, EMA filter, deadzone, 3 channels
    gesture.h/.cpp            click-gesture detector (single vs. double)
    filter.h/.cpp              EMA + deadzone filter (shared by Pots)
  display/
    display.h/.cpp             SSD1306 init + every screen renderer
                                (main menu, running lines, config list,
                                config edit, choice list)
  storage/
    settings_store.h/.cpp      Preferences (NVS) wrappers, per-namespace
                                load/save, schema-version check, reset-all
    defaults.h                  compiled-in default values + tunable
                                 constants for every test
  tests/
    servo_test.h/.cpp
    esc_test.h/.cpp
    stepper_test.h/.cpp
    pwm_test.h/.cpp
    settings_menu.h/.cpp        global Settings screen + live-apply of
                                 pot/encoder/speedometer/fine-range values
    test_common.h/.cpp          shared AutoSweep + coarse/fine pot-fraction
                                 helper, used by every test except Servo
  drivers/
    esc_output.h/.cpp           owns GPIO13, LEDC<->RMT protocol handoff
    pwm_output.h/.cpp           owns GPIO23, dynamic LEDC duty resolution,
                                 live frequency control
    stepper_output.h/.cpp       owns GPIO17/18, fixed 50%-duty LEDC + a
                                 plain digital direction output
    dshot_rmt.h/.cpp            hand-rolled DShot150/300/600/1200 over
                                 RMT — frame build, timing, checksum
    ledc_util.h/.cpp             shared computeDutyResolution(), used by
                                 esc_output.cpp and pwm_output.cpp
    speedometer.h/.cpp           shared pulses-per-rev -> RPM, averaging
                                 window
    rpm_sensor.h/.cpp             IR pulse ISR, raw timestamps only
    ota_manager.h/.cpp            WiFi connect + ArduinoOTA state machine
    status_led.h/.cpp             GPIO2 armed indicator
```

Every test module follows the same shape: `configRowCount()` /
`backRowIndex()` / `autoTestRowIndex()` / `getConfigRow()` / `editRotate()`
/ `editCommit()` / `toggleAutoTest()` / `tick()` / `getRunningLines()`,
dispatched from `main.cpp`'s `loop()` via a set of `isX`/`isXAfterClick`
booleans. Output drivers (`esc_output`, `pwm_output`, `stepper_output`)
are built directly on ESP-IDF's `driver/ledc.h` (not the `ESP32Servo`
Arduino wrapper), each claiming its own dedicated LEDC channel/timer pair
so multiple tests' drivers never collide even though only one test's
outputs are ever live at a time.

## Known Issues / Limitations

- **Servo Test has an unresolved ±1–2 digit pot jitter** on the pulse
  width readout. A power-supply change resolved the same class of issue
  found in PWM Test, but did not resolve it here — root cause not yet
  identified.
- **DShot (150/300/600/1200) is verified only via oscilloscope waveform
  inspection** (frame timing, bit encoding) — not yet validated against a
  real DShot-capable ESC (arming, throttle response, motor behavior). No
  such ESC has been available during development.
- **General PWM Test's frequency ceiling is deliberately capped at
  1,000,000Hz**, well below the confirmed true hardware limit of
  40,000,000Hz (half the 80MHz APB clock) — a fixed encoder step can't
  practically span the full 1Hz–40MHz range, so the ceiling was capped to
  keep it usable rather than exposed as-is.
- **No automated test suite.** The development machine has no
  native/host C++ compiler available, so pure-logic modules were verified
  via temporary on-device serial-harness checks (since reverted) rather
  than a unit-test framework; every hardware-facing behavior is verified
  manually on real hardware.
- Encoder Step (frequency rotation granularity) in PWM Test applies only
  to `Min Freq`/`Max Freq` — `Min us`/`Max us` still use a fixed step
  (its much smaller range never needed a variable one).

## Upcoming Work

- **ESC DShot real-hardware validation**, **Phase 2c (Proshot1000)**, and
  **Phase 2d (bidirectional telemetry / eRPM decode)** — all paused,
  pending access to a real DShot-capable ESC to validate against.
- **Servo Test pot-jitter investigation** — root cause not yet identified.
- Previously declined, could be revisited if it becomes a real problem in
  practice: per-test output ramp/soft-start, OLED contrast/dim timeout.

## License

MIT — see [LICENSE](LICENSE).
