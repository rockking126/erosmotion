# ErosMotion V0.19 Assembly Manual

[Chinese print PDF](../output/pdf/V019_assembly_zh-CN.pdf) · [Historical assembly PDF](../archive/manuals/A1_Assembly_Manual_V011-V013.pdf)

[简体中文](assembly.zh.md) | English

This guide covers unpowered trial assembly. V0.19 supplies the frame, electronics tray and rear cover. Some mechanical parts are older fitting models. Complete fit, load capacity and contact safety remain unverified.

## 1. Prepare

- Use the [V0.19 models](../models/v019/). Choose Full for the frame and electronics parts. Check compatibility before using Retrofit on an existing frame.
- Check the left and right parts in the [reference models](../models/reference/).
- Reference hardware includes two GBM4108H-type motors, two 150 mm MGN12H rails, drive pulleys, idlers, belts, two MT6701 boards and an MKS ESP32 FOC V2.0. The historical routing diagram references 10 mm belts. Check pitch, tooth count and bore against the actual parts.
- Prepare M5×40 idler bolts and nuts, M3×8 screws, M3 heat-set inserts, M2.5×12 screws, M2.5 nuts and 0.5 mm insulating washers. Verify lengths against actual hole depths.

## 2. Print and inspect

Open the 3MF at 100% scale in Bambu Studio. Inspect for warping, cracks, hole alignment and nut-pocket fit. Keep power disconnected and check rail mounting surfaces. Printed fitting shafts and flanges are for positioning only and must not transmit motor torque.

## 3. Mechanical trial assembly

1. Viewed from the front, the left motor mount uses a 7.78 × 15.56 mm rectangular pattern and the right uses a 15.56 × 15.56 mm square pattern. Left and right reverse when viewed from behind. Check both motor faces and center clearance.
2. Loosely fit the rails and motors. Check that the sliders move freely by hand. Seat the M5 nuts in the hex pockets and verify thread engagement and underside clearance.
3. Follow the [historical belt routing diagram](images/V016_Belt_Route.png) for each side. Keep the teeth facing the pulleys and the return runs free. Align the pulley grooves. The clamps secure only the runs nearest the rails. Check actual fit with V0.19.
4. Route the belts loosely and confirm that the clamps can retain both ends before cutting. Move each slider by hand through its travel and check for rubbing, interference and disengagement. Do not run the fitting parts under load.

## 4. Electronics enclosure

Refer to the [V0.19 assembly diagram](images/V019_MKS_Guide.png).

1. Trial-fit the M3 heat-set inserts and M2.5 hex nuts in their respective pockets on tray 10. Avoid overheating the plastic and check that inserts sit flush.
2. Secure the tray to the rear of the frame with M3×8 screws. Trial-fit the board using M2.5×12 screws and insulating washers. Tighten gently and check solder-joint clearance.
3. Check USB-C plug, terminals, antenna and cable exits before fitting cover 11 with the remaining M3×8 screws. Keep ventilation clear and cables away from belts.
4. For a retrofit, check the four existing holes and rear clearance first. Allow approximately 36.2 mm plus cable space behind the frame.

## 5. Final checks

Check that fasteners cannot touch the circuit board, magnets are centered and clear of the encoders, and cables are not pinched. Label both motor and encoder sides. Disconnect VIN and both motors' phase wires before following the [operation manual](operation.en.md). Verify dimensions and wiring against actual parts and manufacturer schematics.
