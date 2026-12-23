# Assembled flight controller

MiBeesFly V0.1, soldered and mounted on the F450 drone. Finished on 23 December 2026.

![The assembled flight controller mounted on the F450 drone](../%281%29HIghLevelDesign%26%28NOTES%29/FlightControllerAssembledonTheDrone.jpg)

| Front | Back |
|---|---|
| [![Assembled carrier, front](MiBeesFly_V0.1_assembled_front.jpg)](../%281%29HIghLevelDesign%26%28NOTES%29/FlightControllerFinalassemblyFront.jpg) | [![Assembled carrier, back](MiBeesFly_V0.1_assembled_back.jpg)](../%281%29HIghLevelDesign%26%28NOTES%29/FlightControllerFinalassemblyBack.jpg) |

- **Front:** BMI323 shuttle board (U4), BMP390 (U5), MMC5983MA (U3), BE-882i GNSS (U2), XR1 Nano
  receiver (U6), microSD module (U7), TCAN3403 CAN module (U8)
- **Back:** NUCLEO-F767ZI (U1), DC-DC converter (U9), XT60 battery input (J9)

## Connectors

Positions are for the front of the board, held as in the photo above with the GNSS at the top left.

| Ref | Label on the board | Where | Pins |
|---|---|---|---|
| J1 | `3901-L0X` | Bottom right | +5 V, GND, sensor TX to PB3 (UART7 RX), sensor RX to PF7 (UART7 TX) |
| J2 | `ESC1` | Right edge, next to the CAN module | GND, ES5V, signal from PB11 |
| J3 | `ESC2` | Bottom right, below J1 | GND, ES5V, signal from PC6 |
| J4 | `ESC2`, **but it's ESC3** | Left edge, next to the `USB(DEBUG)` arrow | GND, ES5V, signal from PD12 |
| J5 | `ESC4` | Top edge, next to the MMC5983MA | GND, ES5V, signal from PA0 |
| J6 | none | Right edge, next to R1 | CAN termination. Close it to put the 100 Ω resistor across the bus |
| J7 | `CANH` / `CANL` / `GND` | Right edge, below J6 | CAN bus: CANH, CANL, GND |
| J8 | `+5V` / `ES5V` | Below J5 | Joins ES5V to the +5 V rail. **Leave it open** |
| J9 | `PW` | Back | XT60 battery input: `+14V8` and `GND` |
| J10 | `+5V` / `GND` | Top left corner | The +5 V rail and GND |

> **Label error on V0.1:** J3 and J4 are both labelled `ESC2`. J4 is really **ESC3**.

## Nucleo jumpers

| Jumper | Setting | Why |
|---|---|---|
| JP3 | E5V | The Nucleo takes its power from the carrier's 5 V rail instead of USB |
| JP1 | Removed | ST asks for this when the board runs from E5V |
| JP6 | Removed | When fitted, it connects PA7 (SPI1 MOSI, to the BMI323) to the Ethernet chip |
| JP7 | Removed | When fitted, it connects PB13 (UART5 TX, to the radio receiver) to the Ethernet chip |

These come from ST's user manual UM1974, which is in
[`STMN32UCLEOBOARD/`](../%281%29HIghLevelDesign%26%28NOTES%29/STMN32UCLEOBOARD/).

## ESC wiring

Only signal and ground go from each ESC to the carrier. **The red wire on every ESC lead stays
disconnected.** The board joins the middle pins of all four ESC connectors (ES5V), so with the red
wires connected, the four 5 V regulators inside the ESCs would be wired in parallel.

## Powering up

1. Take the propellers off. The current test code spins the motors by itself about 3 seconds after
   power-up.
2. Check the jumpers above, and that J8 is open.
3. Check the polarity, then power the XT60 on the back. After any wiring change, use a bench supply
   with a low current limit instead of the LiPo.
4. Check that the Nucleo's green LED LD6 is on.
5. Only then plug USB into the ST-LINK port (CN1). ST's manual says the external power has to be on
   before USB is connected.

If the 5 V rail sits at 2 to 3 V, check the radio receiver first. That was the cause of the short at
the first power-up.
