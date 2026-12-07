#include "Adafruit_VL53L0X.h"

Adafruit_VL53L0X lox = Adafruit_VL53L0X();

void setup() {

  Serial.begin(115200); // Inicia la comunicación serial a 115200 baudios

  while (! Serial) {    // wait until serial port opens for native USB devices
    delay(1);
  }

  if (!lox.begin()) {   // por si hay error en el boot
    Serial.println(F("Fallo al bootear el modulo TOF VL53L0X"));
    while(1){
      error_blink();
    }
  }
  lox.startRangeContinuous();   // start continuous ranging
}

void loop() {
  if (lox.isRangeComplete()) {
    Serial.print("Distance in mm: ");
    Serial.println(lox.readRange());
  }
}

void error_blink() {
  while (1) {
    digitalWrite(LED_BUILTIN, HIGH);
    delay(100);
    digitalWrite(LED_BUILTIN, LOW);
    delay(100);
  }
}