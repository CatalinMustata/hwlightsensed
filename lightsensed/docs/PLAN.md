# lightsensed plan

ESP32-C3 + TCS34725 (I2C) streaming ambient lux + colour to Lumos (macOS menu-bar app, DDC brightness, Auto Mode).
Items marked **(guess)** are unconfirmed.

## Hardware
- ESP32-C3 board with native USB (shows up as /dev/cu.usbmodem*), TCS34725 breakout at I2C addr 0x29.
- I2C0: SDA=GPIO3, SCL=GPIO4 (ESP32-C3 Super Mini; chosen by Catalin, Kconfig `LS_I2C_SDA_GPIO/SCL_GPIO`). Avoids strapping pins 2/8/9. 400 kHz. 3V3 + GND. LED pin on GPIO1 (`LS_LED_GPIO`, driven low at the start of `app_main`; -1 disables). INT unused for now. Sensor powered from 3V3.

## Framework
- ESP-IDF v5.3.2 (matches `.vscode` setup), plain C, new `i2c_master` driver.
- `components/tcs34725`: `tcs_math.[ch]` is pure C (lux, CCT, auto-range) and unit-tested on the host (`make -C test/host test`); `tcs34725.[ch]` is the I2C driver.
- Auto-range ladder over (integration time, gain), steps down at >90% of full scale, up below ~6%.
- Lux uses the ams DN40 coefficients: needs calibration against a real lux meter once the sensor sits behind its diffuser/window **(guess: absolute lux will be off until calibrated)**.

## Protocol v1 (newline-delimited JSON)
```
{"v":1,"type":"hello","fw":"0.1.0","sensor":"tcs34725"}
{"v":1,"type":"sample","t":12345,"lux":142.37,"cct":4980,"c":..,"r":..,"g":..,"b":..,"gain":16,"it":50.4}
{"v":1,"type":"error","msg":"read_failed"}
```
Hosts ignore lines not starting with `{` (ESP_LOG output). Default rate ~4 Hz (`LS_SAMPLE_PERIOD_MS`). Commands host->device (set rate, force gain, calibration scale) come later as the same JSON in the other direction.

## Transport
1. **USB serial first** (native USB-Serial-JTAG, no UART bridge): simplest on macOS, powers the board, no pairing. Lumos opens `/dev/cu.usbmodem*` with plain termios.
2. **BLE later** (NimBLE peripheral): one GATT service, one notify characteristic with a packed binary sample (~12 bytes: u16 flags/ver, f32 lux, u16 cct, u16 r,g,b-normalised) plus a read characteristic for config. Lumos would use CoreBluetooth. Same data model as the JSON, so the Lumos parsing layer can stay transport-agnostic.

## Lumos integration (later, not in this repo)
Sensor source behind a protocol, smoothing (EMA + hysteresis), lux->brightness curve with user bias per monitor, fallback to built-in-display mirroring when the sensor is absent.

## True Tone-style colour shift (design only, not implemented)
Goal: shift the external monitor's white point toward the room light, like True Tone on built-in screens.
- **Data already available:** every sample carries `cct` (K) and raw `r,g,b,c`. Firmware needs no change for a first version. CCT accuracy depends on the sensor window/diffuser and IR correction **(guess: needs calibration against a known light)**.
- **Lumos side, to decide later:** prefer DDC RGB gain (VCP 0x16/0x18/0x1A) when the monitor supports it, probed per monitor. If it doesn't, fall back to a CoreGraphics colour adjustment applied in software (the approach from Catalin's earlier Python script; look at that script for the exact API, e.g. a gamma table / `CGSetDisplayTransferByTable`). Map CCT to per-channel gains with clamping (e.g. 4000-7000 K) and a strength setting.
- **Hysteresis instead of smoothing:** room light colour changes slowly, so no gradual ramps. Only re-apply the shift when the new CCT differs from the last applied value by more than a dead band **(guess: ~150 K, or ~3% of CCT; tune by eye)**, so sensor noise doesn't cause constant tiny updates. Comparing in mired (1e6/K) is better than kelvin, since perceived colour difference is closer to even in mired. Also require the new value to hold for a couple of samples before applying, to ignore brief shadows or passers-by.
- **Kept off by default** and per-monitor opt-in. DDC gain changes persist in the monitor's own settings, so restore the original gains on exit or when Auto Mode stops. The CoreGraphics adjustment resets on its own at logout/sleep, but should still be reset explicitly when Auto Mode stops.
- **Open questions:** do Catalin's monitors expose RGB gain over DDC (else always CoreGraphics); one global target white point or per-monitor offsets.

## Status
- [x] Base firmware builds (IDF 5.3.2, esp32c3), host math tests pass
- [ ] Flash and verify on hardware (wiring unconfirmed)
- [ ] Calibration, BLE, host reader tool
