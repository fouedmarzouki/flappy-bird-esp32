/*
  Scanner I2C : teste plusieurs combinaisons de pins (SDA/SCL normaux et inverses)
  Ouvre le Serial Monitor a 115200 baud.
*/
#include <Wire.h>

struct PinPair { int sda; int scl; };
PinPair combos[] = { {27, 13}, {13, 27}, {21, 22}, {22, 21} };

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("Scan I2C demarre...");
}

void loop() {
  for (auto &c : combos) {
    Wire.begin(c.sda, c.scl);
    bool found = false;
    for (byte addr = 1; addr < 127; addr++) {
      Wire.beginTransmission(addr);
      if (Wire.endTransmission() == 0) {
        Serial.printf("SDA=%d SCL=%d -> TROUVE a l'adresse 0x%02X\n", c.sda, c.scl, addr);
        found = true;
      }
    }
    if (!found) Serial.printf("SDA=%d SCL=%d -> rien\n", c.sda, c.scl);
    Wire.end();
    delay(100);
  }
  Serial.println("-----");
  delay(3000);
}
