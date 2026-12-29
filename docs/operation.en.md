# ErosMotion V0.19 Operation Manual

[Chinese print PDF](../output/pdf/V019_operation_zh-CN.pdf)

[简体中文](operation.zh.md) | English

The current supported procedure is a USB-powered dual-encoder check. Closed-loop motion, AI integration, limits, emergency stop and loaded operation remain unvalidated. Do not test in contact with a person.

## 1. Prepare

Complete the unpowered checks in the [assembly manual](assembly.en.md). Disconnect VIN and both motors' phase wires. Connect USB only after checking the board revision and encoder voltage. Confirm the MT6701 modules are configured for I²C and verify connector orientation and pin assignments against the schematic. Cable colors are not standardized.

## 2. Check wiring

Refer to the [wiring diagram](images/V019_MKS_Wiring.png). The MKS V2.0 sketch assumes M0 uses SDA GPIO19 and SCL GPIO18, and M1 uses SDA GPIO23 and SCL GPIO5. Both use 3.3 V and GND. Leave CS disconnected. Verify 3.3 V compatibility, connector pin order and pull-ups on the actual modules. Other board revisions may differ.

## 3. Upload and read

1. Open the [encoder-check sketch](../firmware/V019_MKS_EncoderCheck/V019_MKS_EncoderCheck.ino) in Arduino IDE.
2. Select ESP32 Dev Module, a compatible Arduino ESP32 package and the actual serial port. The earlier setup used version 2.0.10. Hardware testing remains pending.
3. Upload and open Serial Monitor at 115200 baud. Each channel reports angle, relative movement and an error count.
4. Slowly turn the left and right sides by hand in turn. Check that M0/L and M1/R respond to their respective sides. Angle wraparound at 0° is normal.
5. Save the serial output and unplug USB before changing wiring.

## 4. Troubleshooting

| Display | Check |
| --- | --- |
| NO_ACK | Supply, ground, SDA/SCL, mode and connector orientation |
| TWO_ADDR | Whether two addresses respond on the bus, and wiring |
| READ_ERR or rising err | Connections, cable length, pull-ups and supply stability |
| Static or jumping angle | Magnet position, magnetization direction, gap and mounting |
| BUS_INIT_FAIL | Board configuration and GPIO definitions |

## 5. Finish and limitations

Close the serial monitor and unplug USB. The sketch sends no motion commands. Software pin states cannot replace hardware protection. The archived open-loop experiment is unverified and should not be run directly with motors powered. Before any powered motion test, independently validate the supply, current limiting, mechanical guarding, travel limits and emergency stop.
