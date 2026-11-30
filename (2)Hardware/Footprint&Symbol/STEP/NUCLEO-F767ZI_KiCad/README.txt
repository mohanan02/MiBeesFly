NUCLEO-F767ZI for KiCad
STM32 Nucleo-144 • MB1137 Rev B • ST-LINK section attached

Choose a model

NUCLEO-F767ZI_Factory.step represents ST's F767ZI assembly. It includes
the four inner Zio sockets with their downward tails. The two long outer
Morpho footprints have exposed holes at pins 1–70 and a fitted ground
pair at pins 71–72 of each connector.

NUCLEO-F767ZI_Carrier.step represents the same board with a downward
2 × 35 male header added at CN11 and another at CN12. Use this version
if you plan to fit these headers to your Nucleo. Each optional pin is
modelled as 0.64 mm square, with its tip 8.50 mm below the Nucleo PCB.
The carrier's mating sockets are separate parts.

Attach the model to your existing project

1. Extract the NUCLEO-F767ZI_KiCad folder next to your .kicad_pro file.
2. In PCB Editor, hover over the Nucleo footprint and press E. Open the
   3D Models tab. Remove the existing model entry in this project
   footprint if one is listed, then add the STEP file you selected.
3. For a portable project, the carrier file path in that tab is
   ${KIPRJMOD}/NUCLEO-F767ZI_KiCad/NUCLEO-F767ZI_Carrier.step
4. With the standard Module:ST_Morpho_Connector_144_STLink footprint,
   use scale (1, 1, 1), rotations (0, 0, 0), and X/Y offsets (0, 0).
   The model also shares its origin with the _MountingHoles variant.
   For a custom footprint, align CN11 pin 1 with its corresponding pad.
5. Set the Z offset to the gap from the TOP of the carrier PCB to the
   UNDERSIDE of the Nucleo PCB when the boards are mated. For example,
   a measured 10 mm gap gives a +10 mm Z offset. The correct value
   depends on your headers, sockets and standoffs.
6. Click OK and press Alt+3 to open the 3D Viewer. With the Ethernet
   end pointing down in top view, CN11 is on the left and CN12 on the
   right. Check the USB connectors, Ethernet jack and underside pins
   against the parts you plan to put beneath the module.

Mechanical references

Board outline                   70.00 × 133.34 mm including ST-LINK
PCB thickness                    1.60 mm
Board mounting holes             5 × Ø3.20 mm nominal
Connector pitch                  2.54 mm
STEP X/Y origin                  CN11 pin 1 (KiCad footprint pad 1)
STEP Z origin                    Underside of the Nucleo PCB
Positive X                       Towards CN12
Positive Y                       Towards the ST-LINK USB connector
Positive Z                       Towards the MCU on the component side

The PCB width and length above exclude connector overhang. The model
includes the routed ST-LINK slots and the recessed Ethernet jack.
Connector shells, pushbuttons, jumpers, solder details and board
markings are simplified. Use the clearance model for layout, and
measure the actual mating height and connector openings if making a
tight enclosure.

Source and validation

The geometry was developed for this pack from ST's published MB1137
Rev B layout, drill data and component positions, and the F746ZG/F767ZI
assembly list with STM32F767ZIT6 fitted. The carrier headers use the
nominal dimensions above. Both STEP files were re-imported, checked
against the ST hole coordinates, and attached to KiCad 9.0.2's stock
Morpho footprint for a board-level STEP export. All 148 connector pad
centres in that library footprint agree with ST's design within 0.026 mm.

ST board resources
https://www.st.com/en/evaluation-tools/nucleo-f767zi.html

ST user manual UM1974, sections 7.1, 7.14 and 7.15
https://www.st.com/resource/en/user_manual/dm00244518-stm32-nucleo-144-boards-mb1137-stmicroelectronics.pdf

KiCad PCB Editor, 3D model settings and 3D Viewer
https://docs.kicad.org/9.0/en/pcbnew/pcbnew.html
