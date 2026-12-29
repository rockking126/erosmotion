// V019 / Makerbase MKS ESP32 FOC V2.0 only / Arduino ESP32 Dev Module.
// USB only. Unplug VIN and both motors before connecting USB.
// 115200 baud. No SimpleFOC, no PWM, no command enables the motor drivers.
// M0 / J5 = front left. M1 / J6 = front right. Cable colours are not standardized.
// J5/J6 by schematic pin number: 1 CS (unused), 2 SCL, 3 SDA, 4 GND, 5 3V3.
// MT6701 in I2C mode. Do not strap the module's mode pins by guesswork.
#include <Arduino.h>
#include <Wire.h>

struct EncoderChannel {
  TwoWire &bus;
  const char *label;
  int sda, scl;
  bool ready;
  uint8_t address;
  bool tracking;
  uint16_t raw;
  int64_t total;
  uint32_t errors;
  uint32_t retryAt;
  const char *state;
};
EncoderChannel left  = {Wire,  "M0/L", 19, 18, false, 0, false, 0, 0, 0, 0, "WAIT"};
EncoderChannel right = {Wire1, "M1/R", 23,  5, false, 0, false, 0, 0, 0, 0, "WAIT"};
const int safePins[] = {12,32,33,25,26,27,14};
uint32_t lastPrint = 0;

void initChannel(EncoderChannel &c) {
  c.ready = c.bus.begin(c.sda,c.scl,100000U);
  if (c.ready) c.bus.setTimeOut(20);
  else c.state = "BUS_INIT_FAIL";
}

bool responds(TwoWire &bus, uint8_t address) {
  bus.beginTransmission(address);
  return bus.endTransmission() == 0;
}

bool regByte(TwoWire &bus,uint8_t address,uint8_t reg,uint8_t &value) {
  bus.beginTransmission(address);
  if (bus.write(reg)!=1) { bus.endTransmission(); return false; }
  if (bus.endTransmission(false)!=0) return false;
  if (bus.requestFrom(address, uint8_t(1))!=1 || !bus.available()) return false;
  int data=bus.read();
  if (data<0) return false;
  value=uint8_t(data);
  return true;
}

void sampleChannel(EncoderChannel &c,uint32_t now) {
  if (!c.ready) return;
  if (!c.address) {
    if (int32_t(now-c.retryAt)<0) return;
    c.retryAt=now+700;
    const bool normal=responds(c.bus,0x06);
    const bool alternate=responds(c.bus,0x46);
    if (normal==alternate) { c.state=normal?"TWO_ADDR":"NO_ACK"; return; }
    c.address=normal?0x06:0x46;
  }
  uint8_t hi,lo;
  if (!regByte(c.bus,c.address,0x03,hi) || !regByte(c.bus,c.address,0x04,lo)) {
    c.tracking=false; c.address=0; c.errors++; c.state="READ_ERR";
    c.retryAt=now+700; return;
  }
  uint16_t next=(uint16_t(hi)<<6)|(lo>>2);
  if (!c.tracking) { c.total=0; c.tracking=true; }
  else {
    int delta=int(next)-int(c.raw);
    if (delta>8192) delta-=16384;
    if (delta< -8192) delta+=16384;
    c.total+=delta;
  }
  c.raw=next;
  c.state="OK";
}

void printChannel(const EncoderChannel &c) {
  if (c.tracking) {
    Serial.printf("%s 0x%02X angle=%6.2f deg move=%+7.2f deg err=%lu",
      c.label,unsigned(c.address),c.raw*(360.0/16384),c.total*(360.0/16384),(unsigned long)c.errors);
  } else Serial.printf("%s %s err=%lu",c.label,c.state,(unsigned long)c.errors);
}

void setup() {
  // GPIO12 is the shared gate supply enable on V2.0. Keep it LOW.
  for (int pin:safePins) {pinMode(pin,OUTPUT); digitalWrite(pin,LOW);}
  Serial.begin(115200);
  delay(350);
  Serial.println("V019 USB ONLY / VIN DISCONNECTED / DRIVERS OFF");
  Serial.println("M0/L SDA19 SCL18 | M1/R SDA23 SCL5 | slow hand rotation only");
  initChannel(left);
  initChannel(right);
}

void loop() {
  uint32_t now=millis();
  sampleChannel(left,now);
  sampleChannel(right,now);
  if (uint32_t(now-lastPrint)>=200) {
    lastPrint=now;
    printChannel(left); Serial.print(" | "); printChannel(right); Serial.println();
  }
  delay(15);
}
