# XIAO STM32C5 — Bare-Metal Peripheral Test (STM32CubeIDE / CMake)

A board-bring-up / self-test firmware for the **Seeed XIAO STM32C5**
(STM32C5A3CGT6), buildable from **STM32CubeIDE** or a plain CMake/Ninja
command line, and flashable as a **UF2** via the on-board tinyuf2 bootloader.

It exercises every on-board peripheral and prints PASS/FAIL over a UART
console so a customer (or the production line) can confirm a board is
good in one pass.

---

## 1. Board facts (verified against the Seeed device tree)

| Item | Value |
| --- | --- |
| MCU | STM32C5A3CGT6, single-core Cortex-M33 @ 144 MHz, 1 MB flash / 256 KB RAM |
| Crystals | HSE 48 MHz, LSE 32.768 kHz (both on board) |
| User LED | PB12, active-low (LOW = on) |
| IMU | LSM6DS3TR-C, I2C2 (SCL=PB3 / SDA=PB4), address 0x6A, INT=PC13 |
| CAN | FDCAN2 (TX=PB13 / RX=PB5), transceiver standby STB=PB14 (LOW = normal) |
| Debug UART | USART1 (TX=PA9 / RX=PA10), 115200 8N1 |
| ADC | ADC1: PA0-PA3 = header D0-D3; PA4 = battery voltage sense |
| Battery | enable = PE2 (HIGH = measure), sense = ADC1_CH4 (PA4) |
| Bootloader | tinyuf2 at `0x08000000-0x08007FFF` (32 KB); **app links at `0x08008000`** |
| UF2 family ID | `0x00C5C5C5` |

---

## 2. Prerequisites

| Tool | Version | Notes |
| --- | --- | --- |
| STM32CubeIDE | 2.2.0 | C5 fully supported since 2.1.0 |
| arm-none-eabi-gcc | 13.2 (tested) | any recent 12.x/13.x works |
| CMake | >= 3.20 | |
| Ninja | any recent | |
| Python | 3.x | only for UF2 conversion at the end of build |

### Directory layout (the project is NOT self-contained)

This project expects two sibling directories to sit next to it:

```
<repo-root>/
├── _stm32cubec5/        # ST HAL 2.0 / LL / CMSIS / DFP (the firmware package)
├── src/tools/uf2conv.py # UF2 packaging tool (tinyuf2)
└── xiao_c5_test/        # <-- this project
```

`CMakeLists.txt` references `../_stm32cubec5` (HAL/LL/CMSIS/DFP sources +
headers) and `../src/tools/uf2conv.py` (post-build UF2 generation). Keep
this layout, or edit those two paths in `CMakeLists.txt`.

---

## 3. Build

### Command line (Linux / macOS / Windows)

```sh
cmake -S . -B build -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=cubeide-gcc.cmake \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Output (in `build/`): `xiao_c5_test.elf`, `.bin`, and `.uf2`.

Optimization: Release = `-Os`, Debug = `-Og -g3` (set via
`CMAKE_C_FLAGS_*_INIT` in `CMakeLists.txt`; delete the build dir to
change them — the linker/flag settings are cached).

### From STM32CubeIDE 2.2.0

1. `File → Import → General → Existing Projects into Workspace`, select
   this folder (it already carries `.project` / `.cproject`).
2. The project is CMake-driven (toolchain `cubeide-gcc.cmake`,
   presets `Debug`/`Release`). Select the **Debug** or **Release**
   build configuration and click Build.
3. Both configs build into `Debug/` or `Release/` (Ninja), producing
   the ELF and (via the post-build step) the `.uf2`.

---

## 4. Flash (UF2, no SWD needed for daily use)

1. Build (or take the shipped `.uf2`).
2. Double-click the board **Reset** button to enter DFU; a mass-storage
   drive named **`XIAOC5BOOT`** appears.
3. Drag `xiao_c5_test.uf2` onto the drive. The board auto-resets and
   runs the new app.

> If you ever use ST-LINK/SWD to recover a board: in STM32CubeProgrammer
> choose **Erase Sectors / Necessary only** — **never "Full chip erase"**,
> which would wipe the tinyuf2 bootloader at `0x08000000` (the bootloader
> also has write-protection, but don't rely on it).

---

## 5. Console / wiring

There is **no on-board USB-UART bridge** — the USB-C connector goes to
the MCU's own USB (PA11/PA12). The console is therefore on **USART1**
header pads, not the USB connector. Connect a 3.3 V USB-UART adapter:

| Adapter | XIAO pin | MCU |
| --- | --- | --- |
| RX | D6 / PA9 | MCU TX |
| TX | D7 / PA10 | MCU RX |
| GND | GND | GND |

Open a terminal at **115200 8N1**. (A future revision may add a USB CDC
console so the USB cable alone suffices.)

---

## 6. Commands

| Command | What it does |
| --- | --- |
| `help` | List commands |
| `all` | Run the FULL test set (see warning below) |
| `led` | Toggle PB12 |
| `uart` | USART1 loopback — jumper PA9 -> PA10 first |
| `i2c` | Scan I2C2, expect `0x6A` (IMU) |
| `imu` | LSM6DS3TR-C WHO_AM_I + accel/gyro readout |
| `adc` | Sample ADC1 CH0-CH4 (PA0-PA4) |
| `battery` | Enable PE2, read PA4 battery sense |
| `pwm` | PA8 / TIM1_CH1 1 kHz 50% for 3 s (see limitation) |
| `can` | FDCAN2 internal loopback self-test |
| `can_master` | Two-board CAN: send PING, expect PONG (run `can_slave` on the other board) |
| `can_slave` | Two-board CAN: reply PONG to PING |
| `gpio` | Toggle header pins D0-D15 |

---

## 7. Boot behavior (important)

On power-on the firmware runs a **non-invasive self-check only** — LED,
I2C scan, IMU, ADC. It deliberately does **not** drive the header GPIO,
the IMU heater, CAN TX, or the battery enable, so a board with external
hardware attached is not disturbed.

The full test set (`gpio`, `pwm`, `can`, `battery`, `uart`) is opt-in via
the **`all`** command (or each command individually). `all` prints a
warning first; **disconnect external hardware from the header before
running `all`.**

After the self-check the firmware enters the command loop and blinks the
LED ~1 Hz as a liveness heartbeat. A **fast blink** (no serial needed)
means a fatal init failure or a hard fault.

---

## 8. Known limitations

- **`pwm` targets PA8 / TIM1_CH1, which on this board is the IMU-heater
  control net (per the Seeed device tree: `imu_heater_pwm`), and PA8 is
  NOT broken out to the header.** The test exercises the TIM1 peripheral
  but cannot demonstrate a user-facing PWM pin, and it drives the MEMS
  heater for 3 s. Resolving this (pick a real header PWM pin, or relabel
  the test) is pending a hardware-team decision — see `docs`/review notes.
- The **two-board CAN** test (`can_master`/`can_slave`) needs a second
  XIAO-C5 and a wired CAN bus (CANH-CANH, CANL-CANL, GND-GND, 120 ohm at
  each end if un-terminated). `can` (loopback) alone does not prove the
  external transceiver path.
- `battery` reports `Vbat = raw_mV * 2`, assuming a **1:1 divider**
  (R-top == R-bottom). Confirm the actual divider ratio against the
  schematic before trusting the absolute voltage.
- `printf` is **newlib nano** (`--specs=nano.specs`): `%f` / floating
  conversions are unsupported and print garbage. Keep formats to
  `%d` / `%ld` / `%lu` / `%x` / `%s` / `%c`.

---

## 9. Licensing

- Seeed application sources in this project (`Sources/*.c`, `Sources/*.h`
  authored by Seeed) are under the **MIT** License — see `LICENSE`.
- STMicroelectronics HAL 2.0 / LL / CMSIS / DFP files (under
  `../_stm32cubec5`) retain **ST's** license (Apache-2.0 / SLA terms); see
  the LICENSE files in that package. They are referenced, not vendored,
  by this project.

---

## 10. Troubleshooting

| Symptom | Likely cause / fix |
| --- | --- |
| Fast LED blink, no console | Fatal init failure (e.g. HSE 48 MHz didn't start) — check the crystal / option bytes |
| Build fails on flags / paths | Stale CMake cache — delete `Debug/`, `Release/`, or your build dir and reconfigure |
| CubeIDE Debug import broken | `.cproject` was regenerated with a Windows absolute `<src>` path; it is committed as `.` — re-import cleanly |
| UF2 does not run after drag | App linked at wrong address — confirm `STM32C5A3CGTX_FLASH.ld` keeps FLASH ORIGIN `0x08008000` |
| No `0x6A` on I2C scan | IMU not powered / I2C2 wiring (PB3/PB4 AF9) / wrong pull-ups |
