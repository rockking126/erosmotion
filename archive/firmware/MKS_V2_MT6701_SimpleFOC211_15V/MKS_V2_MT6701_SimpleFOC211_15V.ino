/*
 * MKS ESP32 FOC V2.0 + GBM4108H-120T (11 pole pairs) + MT6701
 * Single motor, detached/unloaded bench test.
 * ESP32 Arduino core 2.0.10 + SimpleFOC 2.1.1 ONLY.
 * Board: ESP32 Dev Module. Serial 115200, Newline.
 * Set MOTOR_CH to 0 or 1, and connect ONLY that motor and sensor.
 * GPIO12 is the SHARED 12 V gate driver supply enable, not independent EN.
 * Official schematic: MKS ESP32 FOC V2.0_SCH.pdf (2024-11-15)
 * MT6701: address 0x06 (or programmed 0x46), read 0x03 then 0x04.
 * USB only first. 15 V current-limited supply for motor test.
 * Serial commands: RUN (2 s max), STOP or ! (stop), HELP.
 * This is open-loop voltage control. Sensor is monitored independently,
 * NOT a closed-loop position controller. No hardware current protection
 * is implemented by this sketch. Never test attached to a person or load.
 */
#include <Arduino.h>
#include <Wire.h>
#include <SimpleFOC.h>
#include <cmath>
#include <cstring>

constexpr int MOTOR_CH = 0;  // 0 = M0, 1 = M1
static_assert(MOTOR_CH == 0 || MOTOR_CH == 1, "Select M0 or M1");
constexpr int PWM_A = MOTOR_CH == 0 ? 32 : 26;
constexpr int PWM_B = MOTOR_CH == 0 ? 33 : 27;
constexpr int PWM_C = MOTOR_CH == 0 ? 25 : 14;
constexpr int SDA_PIN = MOTOR_CH == 0 ? 19 : 23;
constexpr int SCL_PIN = MOTOR_CH == 0 ? 18 : 5;
constexpr int GATE_EN = 12;
constexpr int VIN_ADC = 13;
constexpr int POLE_PAIRS = 11;
constexpr float SUPPLY_V = 15.0f;  // physically use a verified 15 V supply
constexpr float TEST_V = 0.8f;     // commanded voltage amplitude, not current
constexpr float TEST_SPEED = 0.5f; // rad/s, ~4.77 rpm commanded
constexpr uint32_t RUN_MS = 2000;
constexpr uint32_t WARMUP_MS = 80;
constexpr uint32_t READ_MS = 20;
constexpr uint32_t PRINT_MS = 200;
constexpr float MANUAL_DEG = 12.0f;
constexpr float MAX_TRAVEL_DEG = 100.0f;

// Intentionally omit the library's EN argument. GPIO12 is controlled below
// so it stays LOW even if motor.init() calls motor.enable() internally.
BLDCDriver3PWM driver(PWM_A, PWM_B, PWM_C);
BLDCMotor motor(POLE_PAIRS);

uint8_t address = 0;
uint16_t rawAngle = 0;
float angleDeg = 0, previousDeg = 0, travelDeg = 0, manualOrigin = 0;
float vinEstimate = 0;
bool haveAngle = false, manualOK = false, motorReady = false;
bool running = false, gateReady = false, initFault = false;
unsigned int validReads = 0;
uint32_t lastRead = 0, lastGood = 0, lastPrint = 0, lastProbe = 0;
uint32_t startedAt = 0, lastVin = 0;
char line[16];
size_t lineLen = 0;
bool lineOverflow = false;

float wrappedDelta(float a, float b) {
  float d = a - b;
  if (d > 180.0f) d -= 360.0f;
  if (d < -180.0f) d += 360.0f;
  return d;
}

bool ack(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

bool readRegister(uint8_t addr, uint8_t reg, uint8_t &value) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(addr, uint8_t(1)) != 1 || !Wire.available()) return false;
  value = uint8_t(Wire.read());
  return true;
}

bool readAngle(uint16_t &raw) {
  uint8_t hi, lo;
  if (!address) return false;
  // Read in the order required by the datasheet.
  if (!readRegister(address, 0x03, hi)) return false;
  if (!readRegister(address, 0x04, lo)) return false;
  raw = (uint16_t(hi) << 6) | (lo >> 2);
  return true;
}

float readVIN() {
  // Schematic divider: 7.5 k / 1 k. Estimate only, not a calibrated meter.
  uint32_t sum = 0;
  for (int i = 0; i < 4; i++) sum += analogReadMilliVolts(VIN_ADC);
  return (sum / 4.0f) * 0.0085f;
}

bool vinOK() {
  return vinEstimate >= 13.5f && vinEstimate <= 16.5f;
}

void resetManualCheck() {
  manualOK = false;
  validReads = 0;
  haveAngle = false;
}

void stopMotor(const char *reason) {
  // Zero differential PWM first; remove shared gate-driver supply.
  if (motorReady) driver.setPwm(0, 0, 0);
  digitalWrite(GATE_EN, LOW);
  if (motorReady) motor.disable();
  running = false;
  gateReady = false;
  resetManualCheck();
  Serial.printf("STOP: %s; travel=%.2f deg\n", reason, travelDeg);
}

void printHelp() {
  Serial.println("Commands: RUN (one 2s test), STOP or !, HELP");
  Serial.println("USB-only first: rotate the shaft by hand >= 12 deg.");
  Serial.println("Proceed only if angle follows rotation continuously.");
  Serial.println("Then use 15V current-limited VIN, no load, keep power cutoff accessible.");
}

void probeEncoder() {
  const uint8_t next = ack(0x06) ? 0x06 : (ack(0x46) ? 0x46 : 0);
  if (next != address) {
    address = next;
    resetManualCheck();
    if (address) Serial.printf("MT6701 ACK at 0x%02X\n", address);
  }
}

bool prepareMotor() {
  if (motorReady) return true;
  if (initFault) {
    Serial.println("BLOCKED: PWM/motor init fault; reset board.");
    return false;
  }
  digitalWrite(GATE_EN, LOW);
  driver.voltage_power_supply = SUPPLY_V;
  driver.voltage_limit = SUPPLY_V;
  driver.pwm_frequency = 20000;
  // SimpleFOC 2.1.1 driver.init() always returns 0 after configuring PWM.
  // Unlike newer versions, 0 does NOT signal failure here. The legacy
  // driver does not expose a reliable low-level PWM initialization result.
  if (driver.init() != 0) {
    initFault = true;
    Serial.println("ERR: PWM init failed; reset board.");
    return false;
  }
  motor.linkDriver(&driver);
  motor.controller = MotionControlType::velocity_openloop;
  motor.torque_controller = TorqueControlType::voltage;
  motor.voltage_limit = TEST_V;
  motor.velocity_limit = TEST_SPEED;
  // No sensor linked to the motor controller; no electrical zero alignment.
  // In 2.1.1 BLDCMotor::init() returns void, not a success flag.
  motor.init();
  if (!motor.initFOC()) {
    initFault = true;
    driver.setPwm(0, 0, 0);
    driver.disable();
    Serial.println("ERR: motor init failed; reset board.");
    return false;
  }
  motor.disable();
  motorReady = true;
  return true;
}

void requestRun() {
  if (running) {
    Serial.println("Already running; RUN ignored.");
    return;
  }
  if (!address || !haveAngle || validReads < 10 || !manualOK ||
      millis() - lastGood > 100) {
    Serial.println("BLOCKED: confirm encoder and hand-rotate >=12 deg first.");
    return;
  }
  vinEstimate = readVIN();
  if (!vinOK()) {
    Serial.printf("BLOCKED: VIN estimate %.2f V; verify 15V supply.\n", vinEstimate);
    return;
  }
  // Legacy motor initialization may take ~2 s; GATE_EN stays LOW.
  if (!prepareMotor()) return;
  // If a new command arrived during blocking legacy initialization, leave
  // the shared gate supply OFF; the command is processed by the next loop.
  // A line ending remaining in the input queue is harmless but may require
  // sending RUN again, so consume only CR/LF before this check.
  while (Serial.available() && (Serial.peek() == '\r' || Serial.peek() == '\n')) {
    Serial.read();
  }
  if (Serial.available()) {
    Serial.println("BLOCKED: pending command after PWM setup; still idle.");
    return;
  }
  uint16_t fresh;
  if (!readAngle(fresh)) {
    resetManualCheck();
    Serial.println("BLOCKED: encoder lost during setup.");
    return;
  }
  vinEstimate = readVIN();
  if (!vinOK()) {
    Serial.println("BLOCKED: supply changed during setup.");
    return;
  }
  rawAngle = fresh;
  angleDeg = fresh * (360.0f / 16384.0f);
  previousDeg = angleDeg;
  haveAngle = true;
  lastGood = millis();
  travelDeg = 0;
  manualOK = false;
  motor.voltage_limit = 0;
  motor.enable();
  driver.setPwm(0, 0, 0);
  // The unused channel is physically disconnected.
  digitalWrite(GATE_EN, HIGH);
  startedAt = millis();
  lastVin = startedAt;
  running = true;
  gateReady = false;
  Serial.println("RUN: short unloaded open-loop test started.");
}

void processLine() {
  line[lineLen] = '\0';
  if (!lineOverflow) {
    if (!strcmp(line, "RUN")) requestRun();
    else if (!strcmp(line, "STOP")) stopMotor("user command");
    else if (!strcmp(line, "HELP") || !strcmp(line, "?")) printHelp();
    else if (lineLen) Serial.println("ERR: use RUN / STOP / HELP");
  }
  lineLen = 0;
  lineOverflow = false;
}

void serviceSerial() {
  // Bound work per loop; no readString()/blocking serial waits.
  for (int i = 0; i < 32 && Serial.available(); i++) {
    char ch = char(Serial.read());
    if (ch == '!') {
      stopMotor("user !");
      lineLen = 0;
      lineOverflow = false;
    } else if (ch == '\r' || ch == '\n') {
      processLine();
    } else if (lineLen < sizeof(line)-1) {
      if (ch >= 'a' && ch <= 'z') ch -= 'a' - 'A';
      line[lineLen++] = ch;
    } else {
      lineOverflow = true;
    }
  }
}

void serviceSensor() {
  uint32_t now = millis();
  if (!address) {
    if (now - lastProbe >= 1000) {
      lastProbe = now;
      probeEncoder();
    }
    return;
  }
  if (now - lastRead < READ_MS) return;
  lastRead = now;
  uint16_t fresh;
  if (!readAngle(fresh)) {
    if (running) stopMotor("I2C read failed");
    address = 0;
    resetManualCheck();
    Serial.println("ERR: I2C read failed; checking address again.");
    return;
  }
  rawAngle = fresh;
  angleDeg = rawAngle * (360.0f / 16384.0f);
  lastGood = millis();
  if (!haveAngle) {
    previousDeg = angleDeg;
    manualOrigin = angleDeg;
    haveAngle = true;
  }
  const float delta = wrappedDelta(angleDeg, previousDeg);
  previousDeg = angleDeg;
  if (validReads < 1000) ++validReads;
  if (running) {
    travelDeg += delta;
    if (fabsf(delta) > 45.0f || fabsf(travelDeg) > MAX_TRAVEL_DEG) {
      stopMotor("angle jump / travel limit");
    }
  } else if (!manualOK && fabsf(wrappedDelta(angleDeg, manualOrigin)) >= MANUAL_DEG) {
    manualOK = true;
    Serial.println("ENCODER_OK: manual movement detected. Check angle follows shaft.");
  }
}

void setup() {
  // The hardware has a 10k pull-down on shared M_EN.
  digitalWrite(GATE_EN, LOW);
  pinMode(GATE_EN, OUTPUT);
  digitalWrite(GATE_EN, LOW);
  // All driver inputs defined while gate-driver supply is disabled.
  const int allPwm[] = {32, 33, 25, 26, 27, 14};
  for (int p : allPwm) {
    pinMode(p, OUTPUT);
    digitalWrite(p, LOW);
  }
  Serial.begin(115200);
  analogSetPinAttenuation(VIN_ADC, ADC_11db);
  Wire.begin(SDA_PIN, SCL_PIN, 100000);
  Wire.setTimeOut(15);
  delay(100);
  Serial.printf("\nMKS FOC V2.0 + SimpleFOC 2.1.1 (15V) M%d | SDA=%d SCL=%d\n",
                MOTOR_CH, SDA_PIN, SCL_PIN);
  Serial.println("IDLE: motor disabled.");
  printHelp();
  probeEncoder();
}

void loop() {
  serviceSerial();
  // Check before starting an I2C operation.
  if (running && millis() - startedAt >= RUN_MS) stopMotor("2s timeout");
  serviceSensor();
  if (running) {
    const uint32_t now = millis();
    const uint32_t elapsed = now - startedAt;
    if (elapsed >= RUN_MS || now - lastGood > 100) {
      stopMotor("timeout / stale encoder");
    } else if (now - lastVin >= 100) {
      lastVin = now;
      vinEstimate = readVIN();
      if (!vinOK()) stopMotor("VIN outside test range");
    }
    if (running && elapsed >= 1500 && fabsf(travelDeg) < 2.0f) {
      stopMotor("no observed motion");
    }
    if (running && elapsed >= WARMUP_MS) {
      gateReady = true;
      const float ramp = fminf(1.0f, (elapsed - WARMUP_MS) / 300.0f);
      motor.voltage_limit = TEST_V * ramp;
      motor.move(TEST_SPEED);  // open-loop; no motor.loopFOC() required
    }
  }
  uint32_t now = millis();
  if (now - lastPrint >= PRINT_MS) {
    lastPrint = now;
    if (!running) vinEstimate = readVIN();
    if (address && haveAngle && millis() - lastGood <= 100) {
      Serial.printf("raw=%u angle=%.2f deg rad=%.4f VIN~%.2f %s hand=%s d=%.2f\n",
        unsigned(rawAngle), angleDeg, angleDeg * (PI / 180.0f), vinEstimate,
        running ? (gateReady ? "RUN" : "WARMUP") : "IDLE",
        manualOK ? "OK" : "WAIT", travelDeg);
    } else {
      Serial.printf("NO_MT6701 M%d SDA=%d SCL=%d VIN~%.2f\n",
                    MOTOR_CH, SDA_PIN, SCL_PIN, vinEstimate);
    }
  }
  delay(1);
}
