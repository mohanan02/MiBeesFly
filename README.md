# MiBeesFly 🐝

![Status](https://img.shields.io/badge/STATUS-WORK%20IN%20PROGRESS-E60026?style=plastic&labelColor=0D0D0D&logo=github&logoColor=white)
![Phase](https://img.shields.io/badge/PHASE-PCB%20IN%20FABRICATION-1E90FF?style=plastic&labelColor=0D0D0D)

![MCU](https://img.shields.io/badge/MCU-STM32F767ZI-03234B?style=flat&logo=stmicroelectronics&logoColor=white)
![EDA](https://img.shields.io/badge/EDA-KiCad%2010-314CB0?style=flat&logo=kicad&logoColor=white)
![Firmware](https://img.shields.io/badge/Firmware-C%20%7C%20STM32CubeIDE-00599C?style=flat&logo=c&logoColor=white)
![IMU](https://img.shields.io/badge/IMU-BMI323-5A2D82?style=flat)
![Airframe](https://img.shields.io/badge/Airframe-F450%20quad-444444?style=flat)
![Power](https://img.shields.io/badge/Power-4S%20LiPo%20%7C%205200%20mAh-E8730C?style=flat)

I'm building a quadcopter flight controller from scratch: a four-layer carrier PCB I designed in
**KiCad** around a plug-in **STM32 NUCLEO-F767ZI**, running **C firmware** I'm writing in
**STM32CubeIDE**, on an F450 quad. The carrier connects the IMU, barometer, compass, GNSS,
optical-flow/range sensor, microSD logger, radio receiver and four ESCs to the Nucleo.

> **⚠️ Work in progress.** Nothing here has flown, and the board hasn't been powered yet.
> **V0.1 of the carrier PCB has been sent for fabrication.** The firmware is next.

**Last updated:** 8 December 2026 &nbsp;·&nbsp; **Tracking:** [Issues](https://github.com/mohanan02/MiBeesFly/issues) · [Milestones](https://github.com/mohanan02/MiBeesFly/milestones)

## Contents

1. [Status and roadmap](#status-and-roadmap)
2. [The V0.1 carrier PCB](#the-v01-carrier-pcb)
3. [Why build it instead of buying one](#why-build-it-instead-of-buying-one)
4. [Goals and scope](#goals-and-scope)
5. [System architecture](#system-architecture)
6. [Power](#power)
7. [Pin and interface map](#pin-and-interface-map)
8. [Radio control](#radio-control)
9. [Airframe and propulsion](#airframe-and-propulsion)
10. [Design decisions](#design-decisions)
11. [Open items](#open-items)
12. [Build cost](#build-cost)
13. [Repository layout](#repository-layout)
14. [Safety](#safety)
15. [References](#references)
16. [Changelog](#changelog)
17. [License](#license)

---

## Status and roadmap

**The hardware design is finished and the V0.1 board is being made.** The schematic, the four-layer
layout, the custom footprints and the CubeMX pin configuration are all in this repo, along with the
Gerbers that went to the fab. No firmware is committed yet.

| Milestone | Scope | Status |
|---|---|---|
| — | Research and parts procurement | ✅ Done — 15 line items ordered |
| **M1** | High-level design: parts, power tree, interfaces, block diagram | ✅ Done |
| **M2** | Carrier schematic in KiCad | ✅ Done |
| **M3** | Four-layer PCB layout, custom footprints and 3D models | ✅ Done |
| **M4** | Fabrication | 🚧 **V0.1 sent for fabrication** |
| **M5** | Radio bench test on the bare Nucleo (while the PCB is being made) | 🚧 **Next** |
| **M6** | Assembly and power bring-up | ⬜ Waiting on PCB |
| **M7** | Sensors online: drivers in C, starting with the BMI323 | ⬜ |
| **M8** | Stabilised flight: attitude estimation, rate and angle loops, arming, failsafe, first hover | ⬜ |
| **M9** | Altitude hold, then position hold: GNSS outdoors, optical flow + range indoors | ⬜ |

### What happens next

1. **Radio on the bare Nucleo (M5).** Bind the RadioMaster Pocket to the XR1, run the UART5 CRSF
   receiver code with the ESCs disconnected, and watch the channels in STM32CubeIDE. First target:
   move the right stick left and right and see CH1 change. Then check every other channel, and
   switch the Pocket off to confirm the firmware detects signal loss. The receiver code has so far
   only been checked against simulated data, and isn't committed yet.
2. **Power first when the PCB arrives (M6).** Assemble the power section only, then measure the 5 V
   rail on a current-limited bench supply *before* the Nucleo goes in. Then check 3.3 V, bring up
   the BMI323 and log what it measures while tilting the board by hand.
3. **First stabilised hover (M8).** Write the tilt estimator and the motor mixer. With propellers
   removed, verify motor order, motor direction, arming and radio-loss behaviour. Before flying,
   confirm the current draw and thrust margin of the 880 KV / 11×4.7 / 4S combination.
4. **Then altitude hold and position hold (M9),** using GNSS outdoors and optical flow with
   downward range indoors.

---

## The V0.1 carrier PCB

| | |
|---|---|
| Revision | MiBeesFly_FC_V0.1 |
| Tool | KiCad 10 |
| Stack-up | 4 layers: F.Cu signal · In1.Cu **GND** plane · In2.Cu **+5 V** plane · B.Cu signal |
| Mounts | NUCLEO-F767ZI (plugs in), BMI323 shuttle board, BMP390, MMC5983MA, BE-882i GNSS, XR1 Nano receiver, microSD module, TCAN3403 CAN module, DC-DC converter, 4× ESC headers, JST-XH for the 3901-L0X, XT60 battery input |
| Outputs | Gerbers and drill file in [`(2)Hardware/manufacturing/`](%282%29Hardware/manufacturing/) |

### Layout

| Front | Back |
|---|---|
| ![PCB front](%281%29HIghLevelDesign%26%28NOTES%29/%28Front%29MiBeesFly_FC_V0.1.png) | ![PCB back](%281%29HIghLevelDesign%26%28NOTES%29/%28Back%29MiBeesFly_FC_V0.1.png) |

<details>
<summary>PCB editor view and 3D Gerber views</summary>

**PCB editor**

<img width="2000" height="1414" alt="KiCad PCB editor view" src="https://github.com/user-attachments/assets/644f94aa-f33a-4464-85a0-c424d49c2b70" />

**3D view, front**

<img width="770" height="770" alt="3D Gerber view, front" src="https://github.com/user-attachments/assets/5a6982f5-a258-4ece-b149-e95d976ae5a5" />

**3D view, back**

<img width="761" height="758" alt="3D Gerber view, back" src="https://github.com/user-attachments/assets/94d48385-c1c5-408d-bf12-a7ffe7666fd9" />

</details>

The full schematic and every copper, mask, paste and silkscreen layer are exported as PDFs in
[`(2)Hardware/SchematicPDF/`](%282%29Hardware/SchematicPDF/).

---

## Why build it instead of buying one

Off-the-shelf controllers like Matek, Pixhawk and SpeedyBee are cheap and work well. Buying one
would be faster and cheaper, so this isn't about saving money. I want to own the whole stack:
schematic capture, PCB layout, sensor drivers, the fusion filter and the control loops. When I'm
done, every sensor reading and every motor output should trace back to code I wrote and copper I
laid out.

One consequence: a commercial FC has its IMU, magnetometer and barometer built in, and a bare Nucleo
has none. That's why the BMI323, MMC5983MA and BMP390 are on the carrier.

---

## Goals and scope

V0.1 combines a NUCLEO-F767ZI, the custom carrier PCB, external sensor modules and custom C firmware
on an F450 quadcopter. The first objective is reliable sensor acquisition and stabilised flight.
Altitude hold and position hold follow once the power system, motor outputs, control timing and
failsafes have been tested.

| Operating mode | Planned measurements | Intended result |
|---|---|---|
| Stabilised flight | Gyroscope and accelerometer | Controlled angular rates and attitude |
| Altitude hold | IMU and barometer; range measurements when valid | Hold a commanded height within measured limits |
| Outdoor position hold | GNSS, IMU, heading reference and height estimates | Hold position when GNSS quality is adequate |
| Indoor position hold | IMU, optical flow and valid ground range | Limit drift over a lit, textured surface |

**Zero drift is not a specification.** Position error, height error and sensor availability will be
measured under stated conditions. Optical flow doesn't give an absolute position, and leaving valid
sensor conditions needs a defined fallback.

FPV video and a fully integrated MCU board are later additions. CAN is wired out to a header but has
no node on it yet.

---

## System architecture

The Nucleo supplies the MCU, clocking, USB and the ST-LINK debugger. The carrier supplies power,
sensors, connectors and the ESC signal headers. Keeping MCU support circuitry off the first spin
means V0.1 only has to get power, sensors and connectors right.

[![MiBeesFly high-level design](%281%29HIghLevelDesign%26%28NOTES%29/MiBeesFly_HighLevelDesign_v0.1_web.png)](%281%29HIghLevelDesign%26%28NOTES%29/MiBeesFly_HighLevelDesign_v0.1.png)

*High-level design v0.1, from before the schematic. Where it disagrees with this README (bus
assignments, receiver model, CAN FD label), the schematic and the table below are correct.*

### Signal connections (as built in the V0.1 schematic)

```mermaid
flowchart TB
    subgraph SENSORS["Sensors"]
        IMU["`BMI323
IMU`"]
        BARO["`BMP390
Barometer`"]
        MAG["`MMC5983MA
Magnetometer`"]
        GNSS["`BE-882i
GNSS + IST8310`"]
        FLOW["`3901-L0X
Flow + range`"]
    end

    MCU["`NUCLEO-F767ZI
on V0.1 carrier`"]

    subgraph IO["Control, logging, expansion"]
        RX["`XR1 Nano
ELRS receiver`"]
        SD["`microSD
module`"]
        CAN["`TCAN3403
CAN transceiver`"]
    end

    ESC["`Four 40 A ESCs`"]
    MOTORS["`Four X2216
880 KV motors`"]

    IMU -->|"SPI1 + INT1/INT2"| MCU
    BARO -->|"SPI2 + INT"| MCU
    MAG -->|"I2C2"| MCU
    GNSS -->|"UART4 + I2C1 (compass)"| MCU
    FLOW -->|"UART7"| MCU

    RX <-->|"UART5 / CRSF"| MCU
    MCU -->|"SPI4"| SD
    MCU <-->|"CAN1"| CAN

    MCU -->|"PWM x4"| ESC
    ESC -->|"3-phase"| MOTORS

    classDef compute fill:#dce8ff,stroke:#365eab,color:#111
    classDef sensors fill:#e2f3e6,stroke:#387847,color:#111
    class MCU compute
    class IMU,BARO,MAG,GNSS,FLOW sensors
```

### Compute

| | |
|---|---|
| Board | NUCLEO-F767ZI (Nucleo-144, ST board MB1137) |
| MCU | STM32F767ZIT6, Arm Cortex-M7 with double-precision FPU |
| Debug | On-board ST-LINK/V2-1, kept working by powering through E5V |
| Mating | Plugs into the carrier through a custom `NUCLEO_STM32F767ZI` footprint |

---

## Power

```mermaid
flowchart TB
    BAT["`4S LiPo 5200 mAh
14.8 V nominal, 16.8 V full`"]
    XT60["`XT60 input
on carrier`"]
    ESC["`Four ESCs
and motors`"]
    BUCK["`DC-DC step-down
(DFR1015)`"]
    V5["`+5 V rail
In2.Cu plane`"]
    E5V["`Nucleo E5V`"]
    MODS["`5 V modules:
receiver, GNSS, SD, sensors`"]
    V33["`3.3 V output`"]

    BAT --> XT60
    XT60 --> ESC
    XT60 --> BUCK
    BUCK --> V5
    BUCK --> V33
    V5 --> E5V
    V5 --> MODS
```

| Rail | Source | Feeds |
|---|---|---|
| 14.8 V nominal (16.8 V full) | 4S 5200 mAh 120C LiPo, XT60 | Four ESCs, DC-DC converter |
| **+5 V** | DC-DC step-down module | Nucleo **E5V** input, XR1 receiver, GNSS, SD module and the 5 V sensor modules |
| +3.3 V | DC-DC step-down module's 3.3 V output | 3.3 V modules on the carrier |

**Nucleo power is through E5V.** This keeps the Nucleo's own 3.3 V regulator and the ST-LINK
working, so I can still flash and debug in STM32CubeIDE with the board on the carrier. The Nucleo's
power-source jumper has to be set to E5V (see UM1974), and E5V should be up before USB is plugged in.

> **Build rule:** the ESCs' built-in 5 V UBECs are **not** used. Paralleling four BECs causes
> circulating currents. The **red wire on all four ESC servo leads stays disconnected**: only signal
> and ground go to the carrier.

---

## Pin and interface map

From the V0.1 schematic and [`CubeMX_IOC setup.ioc`](%282%29Hardware/CubeMX_IOC%20setup/).

| Function | Peripheral | MCU pins | Notes |
|---|---|---|---|
| BMI323 IMU | **SPI1** | SCK PA5 · MISO PA6 · MOSI PA7 · CS PD14 | INT1 on PD15, INT2 on PF12 |
| BMP390 barometer | **SPI2** | SCK PB10 · MISO PC2 · MOSI PB15 · CS PF3 | INT on PB1 |
| microSD logger | **SPI4** | SCK PE2 · MISO PE5 · MOSI PE6 · CS PE4 | Blackbox logging |
| MMC5983MA magnetometer | **I2C2** | SDA PF0 · SCL PF1 | |
| BE-882i compass (IST8310) | **I2C1** | SCL PB6 · SDA PB9 | |
| BE-882i GNSS | **UART4** | TX PC10 · RX PC11 | |
| XR1 receiver | **UART5** | TX PB13 · RX PB12 | CRSF |
| 3901-L0X flow + range | **UART7** | TX PF7 · RX PB3 | MSP, on a 4-pin JST-XH |
| CAN | **CAN1** | TX PD1 · RX PB8 | TCAN3403 module, CANH/CANL to a header, jumper-selectable 100 Ω termination |
| ESC1 | TIM2_CH4 | PB11 | PWM |
| ESC2 | TIM3_CH1 | PC6 | PWM |
| ESC3 | TIM4_CH1 | PD12 | PWM |
| ESC4 | TIM5_CH1 | PA0 | PWM |
| Debug console | USART3 | PD8 / PD9 | **Reserved**: ST-LINK virtual COM port |

The four ESC outputs are on four different timers. Their periods have to be configured identically
in firmware so the motors update at the same rate.

---

## Radio control

RadioMaster Pocket (ELRS) transmitter bound to a RadioMaster XR1 Nano receiver, on UART5 with CRSF.

| Channel | Function |
|---|---|
| CH1 | Roll |
| CH2 | Pitch |
| CH3 | Throttle |
| CH4 | Yaw |
| CH5 | Arm request |
| CH6–CH16 | Mapped in the channel map spreadsheet |

All 16 channels are defined in my channel map and bench worksheet. The receiver code has been
checked with simulated data only. Reading real sticks and switches on the STM32 is the next test.

---

## Airframe and propulsion

| | |
|---|---|
| Frame | F450 carbon fibre, 4-axle |
| Motors | SunnySky X2216 **880 KV** ×4, flat shaft (needs prop adapters) |
| ESCs | 40 A, 2–4S ×4 (+1 spare); built-in UBECs unused |
| Props | **11×4.7** (1147) carbon fibre |
| Battery | 4S 5200 mAh 120C LiPo, XT60, about 376 g |
| Radio | RadioMaster Pocket (ELRS) + XR1 Nano receiver |

---

## Design decisions

| Decision | Choice | Reasoning |
|---|---|---|
| MCU | STM32F767ZI on NUCLEO-F767ZI | The fusion filter and control loops are floating-point heavy. The M7's double-precision FPU helps |
| Board approach | Carrier PCB around a plug-in Nucleo | Keeps MCU support circuitry off the first spin |
| PCB stack-up | 4 layers with GND and +5 V planes | Solid return paths for the SPI buses and a low-impedance 5 V supply |
| Nucleo power | 5 V into E5V | Keeps the on-board regulator and ST-LINK working for debugging |
| IMU | BMI323 shuttle board on SPI1, both interrupts wired | Evaluate the part before committing to a bare footprint; SPI for bandwidth and latency |
| Barometer | BMP390 on its own SPI bus | Keeps it off the I²C buses and gives it a data-ready interrupt |
| Logging | microSD module on SPI4 | Tuning without logs is guesswork |
| ESC power | Dedicated buck, UBECs disconnected | Avoids paralleling four regulators |
| Motors and props | X2216 880 KV with 11×4.7 | Low KV to swing a larger, slower prop for hover efficiency. Current draw still to be verified |
| Expansion | CAN1 via TCAN3403 to a header | Room for future peripherals without a board respin |

---

## Open items

🔴 high · 🟠 medium · 🟡 low

| | Item | Why it matters |
|---|---|---|
| 🔴 | **Verify 880 KV / 11×4.7 / 4S current draw and thrust margin** | 11-inch props on 4S push the X2216 close to its limit. Check against SunnySky's thrust table, then measure on the bench with props on before flight |
| 🟠 | **No battery voltage sensing on V0.1** | A low-battery failsafe needs the pack voltage on an ADC pin. Not on this board, so it needs a workaround or V0.2 |
| 🟠 | **No buzzer or status LED on V0.1** | Arming state, failsafe and low battery should be obvious from the ground |
| 🟠 | **IST8310 vs MMC5983MA** | Both compasses are wired. Decide whether to use one, or fuse both |
| 🟡 | **ESC protocol** | PWM for now. Check whether the 40 A ESCs support OneShot125 or DShot |
| 🟡 | **Nothing on the CAN bus yet** | The transceiver is wired, but no CAN node has been chosen |
| 🟡 | **Mass and thrust budget** | A Nucleo-144 is heavier than a commercial FC. Confirm thrust-to-weight stays near 2:1 with everything fitted |
| 🟡 | **Prop clearance** | 11-inch props on a 450 mm frame leave about 40 mm between tips. Check frame plates, landing gear and GPS mast too |
| 🟡 | **Input protection** | Check reverse-polarity and inrush behaviour on the XT60 input during power bring-up |

Resolved since the last README: Nucleo power input (**E5V**), receiver model (**XR1**),
bus and pin allocation (CubeMX `.ioc` and schematic), SD card interface (**SPI4 module**) and
carrier mating (custom Nucleo footprint).

---

## Build cost

**About NZ$985 so far** across 15 parts line items, tracked in
[`(4)Drone_Build_ComponentsList.xlsx`](%284%29Drone_Build_ComponentsList.xlsx). PCB fabrication isn't
in that total yet.

Still to buy (see the **Still Needed** sheet):

- **LiPo balance charger.** This blocks every powered test, not just flight
- FPV camera, VTX and antenna, and goggles or a phone receiver
- Assembly bits: battery strap, XT60 connectors, GPS mast, vibration dampers, LiPo bag, wire, heat shrink

---

## Repository layout

```
(1)HIghLevelDesign&(NOTES)/
    MiBeesFly_HighLevelDesign_v0.1*.png       Original block diagram (full size + web copy)
    (Front)/(Back)MiBeesFly_FC_V0.1.png       PCB renders used in this README
    PCB_3D_view_front/back.png                3D views
    MiBeesFly(PCB print).pdf                  Printable PCB plot
    MiBeesFly_NOTES.docx                      Working notes
    DATASHEET_for_all_module/                 BMI323 and BE-882i datasheets
    STMN32UCLEOBOARD/                         ST reference docs: UM1974, DB3171, TN1235, MB1137 source
(2)Hardware/
    MiBeesFly_FC_V0.1/                        KiCad project: schematic, four-layer PCB
    Footprint&Symbol/                         Custom symbol library, footprints (.pretty) and 3D models
    CubeMX_IOC setup/                         STM32CubeMX pin configuration
    SchematicPDF/                             Schematic and per-layer PDFs
    manufacturing/                            Gerbers, drill file and zip sent to the fab
(3)Firmware(Software)/                        STM32CubeIDE C project          [placeholder]
(4)Drone_Build_ComponentsList.xlsx            Parts ordered, costs, still needed
(5)FullyAssemble/                             Assembly notes, wiring, photos  [placeholder]
```

---

## Safety

A 450 quad with 11-inch props on 4S isn't a toy, and I'm treating it that way.

- **Props off the motors for every bench test.** No exceptions.
- **ESCs disconnected** for the radio bench test.
- Power rails metered on a current-limited supply before the Nucleo goes into the carrier.
- LiPos charged and stored in a fire-safe bag.
- No armed testing until radio-loss failsafe has been verified on the bench.
- First flights tethered or in open space, well clear of people.
- Flying within **CAA Part 101** in New Zealand.

---

## References

In `(1)HIghLevelDesign&(NOTES)/STMN32UCLEOBOARD/`:

- **UM1974**: Nucleo-144 user manual. Connector pinouts, solder bridges, power-supply modes (E5V)
- **DB3171**: Nucleo-144 data brief
- **MB1137 schematics** (`MB1137.pdf` and Altium source)
- **TN1235**: ST-LINK derivatives overview

In `(1)HIghLevelDesign&(NOTES)/DATASHEET_for_all_module/`: BMI323 and BE-882i datasheets.

Needed for firmware, not yet in the repo: STM32F767 datasheet (**DS11532**) and reference manual
(**RM0410**). For flight-control concepts and safety checks: [PX4 docs](https://docs.px4.io/).

---

## Changelog

| Date | What I did |
|---|---|
| 2026-12-08 | README rewritten for the current state: PCB in fabrication, pin map from the schematic, power via E5V, radio channel map, updated roadmap and open items |
| 2026-12-05 | Added schematic and per-layer PDFs |
| 2026-12-04 | Final PCB edits; Gerbers generated and compressed; PCB renders and 3D views added. **V0.1 sent for fabrication** |
| 2026-12-02 | Routed the four-layer board, final review |
| 2026-12-01 | Pin mapping and component placement; STM32F767ZI symbol and Nucleo footprint |
| 2026-11-28 → 30 | Custom symbols and footprints (XR1 Nano, SD module, CAN module, DC-DC converter); full schematic completed |
| 2026-11-16 | Architecture complete: BMI323 selected, power tree defined, CAN and SD logging added |
| 2026-11-15 | Added 33 issues across 9 milestones; wiki created |
| 2026-11-14 | Added ST reference docs and MB1137 source |
| 2026-11-08/09 | Placed the first parts orders |

---

## License

Apache License 2.0. See [LICENSE](LICENSE).

ST reference material under `(1)HIghLevelDesign&(NOTES)/STMN32UCLEOBOARD/` is STMicroelectronics'
work, distributed under ST's own terms, not Apache 2.0.
