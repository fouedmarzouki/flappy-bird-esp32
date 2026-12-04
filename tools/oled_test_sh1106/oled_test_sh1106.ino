/*
  Test OLED SH1106 : affiche HELLO et un cadre autour de l'ecran.
  Pins : SDA=27, SCL=13, adresse 0x3C
  Librairie a installer : "Adafruit SH110X"
*/
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

Adafruit_SH1106G display = Adafruit_SH1106G(128, 64, &Wire, -1);

void setup() {
  Serial.begin(115200);
  Wire.begin(27, 13);
  if (!display.begin(0x3C, true)) {
    Serial.println("begin FAILED");
    while (true) delay(10);
  }
  Serial.println("begin OK");
  display.clearDisplay();
  display.drawRect(0, 0, 128, 64, SH110X_WHITE);
  display.setTextSize(2);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(20, 24);
  display.println("HELLO");
  display.display();
}

void loop() {}
