# Espresso HX PID

An open source boiler pressure controller for heat exchanger (HX) espresso machines. It replaces the mechanical pressurestat with a pressure sensor, a PID loop and a solid state relay (SSR), and shows the boiler pressure on a small OLED.

It was designed for the Rocket Appartamento. Other HX machines with a similar boiler should work, but will need their own tuning.

> [!WARNING]
> This project switches mains voltage to the heater of a pressurized steam boiler. Mistakes can cause electrocution, fire, burns or an explosion.
>
> - Never remove or bypass the machine's original safety thermostat and pressure relief valve. An SSR can fail stuck on, and firmware can't stop that.
> - Unplug the machine and let it cool and depressurize before working on it.
> - Only build this if you are qualified to work on mains wiring. You do so at your own risk.

## Status

Work in progress. The firmware builds, and the control loop has been tested against a simulated boiler, but **it has not yet been validated on a real machine**. See [Known issues](#known-issues) before building the board.

## Features

- PID control of boiler pressure, 1.10 bar by default
- Two buttons to change the target in 0.05 bar steps, from 0.50 to 1.50 bar
- OLED showing the measured and target pressure
- Heater forced off on a sensor fault or at 1.70 bar and above
- Watchdog that resets the controller if the firmware hangs
- Serial log of target, pressure and heater duty for tuning

The target pressure is not saved. It returns to 1.10 bar at power up.

## How it works

```mermaid
flowchart LR
    S[Pressure sensor] --> A[ADC and filter] --> P[PID]
    B[Buttons] --> T[Target pressure] --> P
    P --> R[SSR] --> H[Boiler heater]
    A --> D[OLED]
    T --> D
```

In an HX machine, steam pressure in the boiler tracks its temperature, so controlling pressure controls temperature. The PID sets how long the SSR is on in each 2 second window.

## Hardware

| Part | Details |
|---|---|
| Microcontroller | STM32G030C8T6 |
| Pressure sensor | 0-30 PSI, 5V supply, linear 0.5-4.5V output |
| Display | 1.3" 128x64 I2C OLED, SH1106 controller |
| Heater switch | External SSR with a 5V DC control input, rated for the heater and properly heatsinked |
| Power | 5V over USB-C. The USB port is power only |

The board also has a footprint for an M24C02 EEPROM (U4), which the firmware doesn't use yet.

### Connectors

**J6: sensor and SSR** (JST PH, 5 pin)

| Pin | Signal |
|---|---|
| 1 | Sensor 5V |
| 2 | Sensor signal |
| 3 | Sensor ground |
| 4 | SSR + (5V) |
| 5 | SSR - (switched to ground) |

**J5: OLED** (4 pin)

| Pin | Signal |
|---|---|
| 1 | GND |
| 2 | 3.3V |
| 3 | SCL |
| 4 | SDA |

**J2: debug** (14 pin, 1.27mm). SWD and UART, in the STDC14 layout used by the ST-LINK/V3.

### Known issues

- **No pulldown on the SSR gate (board v1.0).** The gate of Q4 floats while the MCU is in reset, being programmed or blank, so the heater could turn on. Add a resistor of about 10k from Q4's gate to ground before connecting an SSR.
- **The sensor supply is slightly below 5V**, because of the diode at the USB input. If your sensor's output scales with its supply, it will read low and the boiler will run at a higher pressure than shown. Compare the display with the machine's gauge.
- **A plausible but wrong sensor reading can't be detected**, for example from a blocked sensor line. The machine's own safety devices are the only protection then.

## Repository layout

| Path | Contents |
|---|---|
| [`firmware/`](firmware/) | STM32 firmware (C, CMake, STM32CubeMX) |
| [`PCB/`](PCB/) | KiCad 10 schematic, layout and libraries |
| [`PCB/production/`](PCB/production/) | Gerbers, BOM and placement files for ordering boards |
| [`FreeCAD/`](FreeCAD/) | 3D models of the display, standoffs and button |

## Getting started

1. Order the board using the files in `PCB/production/`, and fix the gate pulldown described above.
2. Build and flash the firmware. See the [firmware README](firmware/README.md).
3. With the SSR's mains side disconnected, check the display and buttons. Unplug the sensor and check that the display shows `NO SENSOR`.
4. Connect the heater and supervise the first heat up, comparing the display with the machine's gauge.
5. [Tune the PID](firmware/README.md#tuning) for your machine.

## Contributing

Issues and pull requests are welcome. For firmware changes, please check that both the Debug and Release presets build without warnings, and say what hardware you tested on.

## License

The original work in this repository is under the [MIT License](LICENSE). Third party parts keep their own licenses:

| Component | License |
|---|---|
| SH1106 driver and fonts (`firmware/Core/Src/app/sh1106/`) | [GPL v3 or later](firmware/Core/Src/app/sh1106/LICENSE) |
| STM32 HAL (`firmware/Drivers/STM32G0xx_HAL_Driver/`) | [See license](firmware/Drivers/STM32G0xx_HAL_Driver/LICENSE.txt) |
| CMSIS (`firmware/Drivers/CMSIS/`) | [See license](firmware/Drivers/CMSIS/LICENSE.txt) |

The firmware links the GPL display driver, so compiled firmware must be distributed under the terms of the GPL v3.

This project is not affiliated with or endorsed by Rocket Espresso. Product names belong to their owners.
