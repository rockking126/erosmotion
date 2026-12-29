# ErosMotion

[简体中文](README.md) | English

An open-source, 3D-printable stroker motion platform intended for future AI integration. Inspired by [Tempest MAx's OSR2](https://www.patreon.com/tempestvr/posts/new-machine-meet-33663179), ErosMotion explores an independently designed dual-belt mechanism with linear rails and BLDC motors.

## Status

The current mechanical iteration is **V0.19**, designed around the MKS ESP32 FOC V2.0 board. The repository includes printable models, STEP geometry, earlier static-fit parts, wiring references and a dual MT6701 encoder-check sketch.

## Manuals

- [Assembly manual](docs/assembly.en.md) · [Chinese print PDF](output/pdf/V019_assembly_zh-CN.pdf)
- [Operation manual](docs/operation.en.md) · [Chinese print PDF](output/pdf/V019_operation_zh-CN.pdf)
- [Historical V0.11 to V0.13 assembly PDF](archive/manuals/A1_Assembly_Manual_V011-V013.pdf) is retained for comparison.

To regenerate the Chinese print editions, run `python3 tools/build_manual_pdfs.py` with Pandoc and LibreOffice installed.

V0.19 contains the frame, board tray and rear cover. Some other mechanical parts come from earlier static-fit iterations in `models/reference/`. Their fit with V0.19 and their load capacity remain unverified. The STEP file provides editable geometry. The original parametric V0.19 design script and a fully constrained assembly tree are unavailable.

The V0.19 sketch only reads encoders. A verified dual-axis closed-loop motion controller and AI integration are not yet available. No load, thermal, fatigue, emergency-stop or body-contact safety validation has been completed.

## Files

- `models/v019/` contains the full and retrofit 3MF layouts, STEP geometry and individual STLs.
- `models/reference/` contains older static-fit STLs. Check each part against the actual hardware.
- `firmware/V019_MKS_EncoderCheck/` contains the USB-only encoder-check sketch.
- `docs/images/` contains assembly, wiring and earlier belt-routing references.
- `archive/` contains historical print plates and an unverified single-motor experiment.
- `tools/` contains mesh extraction and file-structure checks.

## Hardware and fitting

The design references two GBM4108H-type motors, two 150 mm MGN12H rails, two MT6701 encoder boards, a MKS ESP32 FOC V2.0 board and two belt drives. The earlier belt layout uses 10 mm belts. Verify all dimensions against your parts.

Viewed from the front, the left motor mount has a 7.78 × 15.56 mm rectangular pattern and the right has a 15.56 × 15.56 mm square pattern. The tray was designed for an approximately 52 × 52 mm board with 48 × 48 mm hole spacing. Check connector clearance, screw lengths and the M5×40 idler fasteners before assembly.

## Encoder check

Open `firmware/V019_MKS_EncoderCheck/V019_MKS_EncoderCheck.ino` in Arduino IDE, select ESP32 Dev Module and use the serial monitor at 115200 baud. The sketch uses the ESP32 Arduino Wire library. It reports angles, relative movement and read errors.

**Disconnect VIN and both motors' phase wires before testing. Use USB power only.** Verify the exact board revision, connector orientation and 3.3 V encoder compatibility against the manufacturer's schematic. The reference wiring image may differ from the view at the cable end. The sketch assumes M0 uses SDA19/SCL18 and M1 uses SDA23/SCL5. It sets the listed driver pins low, but provides no hardware safety guarantee.

## Future AI integration

The proposed direction is a host application that converts AI-generated motion into bounded commands, with a separate real-time controller executing them. Protocol design, mapping, limits and emergency-stop handling remain to be implemented and validated.

## License and attribution

Original project files are released under the [MIT License](LICENSE). OSR2 is credited to Tempest MAx. No original OSR2 design files are bundled, and compatibility with OSR2 parts or protocols has not been verified. Product names belong to their respective owners. See the [Makerbase V2.0 repository](https://github.com/makerbase-motor/MKS-ESP32FOC/tree/MKS-ESP32-FOC-V2.0) for manufacturer documentation.
