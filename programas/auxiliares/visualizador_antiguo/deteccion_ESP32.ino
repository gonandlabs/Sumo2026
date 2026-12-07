#include <Wire.h>
#include "VL53L0X.h"
#include <ESP32Servo.h>

Adafruit_VL53L0X lox = Adafruit_VL53L0X();
Servo radar;  // create servo object to control a servo

int radarPos = 0;    // variable to store the servo position
int radarDelay = 50; // delay in milliseconds between servo movements
int freshRange = 0; // variable to store the latest range measurement
int threshold = 800; // Umbral máximo para las mediciones del sensor (en mm)


const int numSensores = 3;          // Número de sensores VL53L0X
const int xshut_pins[numSensores] = {25,33,32};     // Pines XSHUT 
const int Umbral = 1000;          // Distancia en mm para considerar detección
unsigned long lastRead = 0;

int pinServo = 18;

int rangos[18]; // Array para almacenar los rangos medidos en cada posición del servo

void setup() {
  Wire.begin(21,22);         
  myservo.setPeriodHertz(50);
  myservo.attach(servoPin, 1000, 2000);  
  radar.write(0); // Inicializa el servo en la posición 0 grados
  radarPos = 0; // Inicializa la variable de posición del servo

  // ###################### Comunicación Serial y Boot del Sensor ######################

  Serial.begin(115200); // Inicia la comunicación serial a 115200 baudios

  while (! Serial) {    // wait until serial port opens for native USB devices
    delay(1);
  }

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
    barrido();
}
    // ###################### FUNCIONES ######################

void error_blink() {
  while (1) {
    digitalWrite(LED_BUILTIN, HIGH);
    delay(100);
    digitalWrite(LED_BUILTIN, LOW);
    delay(100);
  }
}

void detectar() {
  if (millis() - lastRead >= 20) {
    lastRead = millis();

    for (int i = 0; i < numSensores; i++) {
      int distancia = sensor[i].readRangeContinuousMillimeters();
      Serial.print(distancia);
      Serial.print("\t"); 
      freshRange = distancia[0];
    }
    Serial.println();
  }
}

void barrido(){
    for (int i = 0; i < 180; i += 10) {     // BARRIDO DERECHA A IZQUIERDA

        radarPos = radarPos + 10; // Incrementa la posición del servo en 10 grados
        radar.write(radarPos); // Mueve el servo a la nueva posición
        delay(radarDelay); // Espera un momento para que el servo se mueva
        
        detectar();
        rangos[i/10] = freshRange;
    }
    displayRangos();

    interesante();

    for (int i = 180; i > 0; i -= 10) {     // BARRIDO IZQUIERDA A DERECHA

        radarPos = radarPos - 10; // Incrementa la posición del servo en 10 grados
        radar.write(radarPos); // Mueve el servo a la nueva posición
        delay(radarDelay); // Espera un momento para que el servo se mueva
        
        detectar();
        rangos[i/10] = freshRange;
    }
    reset();
    displayRangos();

    interesante();
}

void reset(){
    radar.write(0); // Mueve el servo de vuelta a la posición 0 grados
    radarPos = 0; // Reinicia la variable de posición del servo
}

void displayRangos(){
  for (int i = 0; i < 18; i++) {
    int valor = rangos[i];
    if (valor > threshold) valor = threshold; // Limita el valor máximo a 2000 mm para evitar valores erráticos
    Serial.print(valor);
    if (i < 17) Serial.print(" ,"); // Agrega una coma después de cada valor excepto el último
  }
  Serial.println();
}

//void interesante(){
//    for (int i = 0; i < 18; i++) {
//        if (rangos[i] < threshold) {
//            Serial.print("Objeto detectado en posición ");
//            Serial.print(i * 10);
//            Serial.print(" grados con distancia de ");
//            Serial.print(rangos[i]);
//            Serial.println(" mm");
//        }
//    }
//}


