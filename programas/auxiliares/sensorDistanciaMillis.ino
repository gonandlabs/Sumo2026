//MUCHAS GRACIAS SANTI POR PROVEER EL PROGRAMA
//                                      -Gonie
// placa esp32 dev module

#include <Wire.h>
#include "VL53L0X.h"

const int numSensores = 3;          // Número de sensores VL53L0X
const int xshut_pins[numSensores] = {25,33,32};     // Pines XSHUT 
const int Umbral = 1000;          // Distancia en mm para considerar detección
unsigned long lastRead = 0;

VL53L0X sensor[numSensores];  // Array de objetos sensor para cada VL53L0X

void setup() {

  Serial.begin(115200);
  Wire.begin(21,22);                   // Inicia la comunicación I2C en el ESP32, los pines SDA y SCL son 21 y 22 respectivamente
  
  
  for (int i = 0; i < numSensores; i++) pinMode(xshut_pins[i], OUTPUT), digitalWrite(xshut_pins[i], LOW);     // Apaga todos los sensores y ponemos los pines como salida

  for (int i = 0; i < numSensores; i++) {         // Enciende cada sensor uno por uno, asigna una dirección única y lo inicia
    delay(10);
    digitalWrite(xshut_pins[i], HIGH);
    delay(10);

    sensor[i].init();             // IMPORTANTE: init antes de setAddress
    sensor[i].setAddress(0x30 + i);
    sensor[i].startContinuous();
  }
}

void loop() {
  detectar();
}



void detectar() {
  if (millis() - lastRead >= 20) {
    lastRead = millis();

    for (int i = 0; i < numSensores; i++) {
      int distancia = sensor[i].readRangeContinuousMillimeters();
      Serial.print(distancia);
      Serial.print("\t"); 
    }
    Serial.println();
  }
}