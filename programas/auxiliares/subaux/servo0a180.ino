// DANA_main
// placa: esp32 dev module
// Gonzalo Andrés Gómez + Santiago Maldonado (sensor distancia)

// Layout de pines
// 2 Luz de encendido
// 13-26 Motor A
// 14-27 Motor B
// 23 Sensor linea
// Lineas xshut 25,33,32
// VL53L0X SDA 21 SCL 22
// servo radar izquierdo 5
// servo radar derecho 18


// Librerías
#include <Wire.h>
#include "VL53L0X.h"
#include <ESP32Servo.h>

// Estado del programa
bool debugging = false;
bool visualizadorPython = true;

// Definición de pines
#define LED_PIN 2
#define MOTOR_A_PIN1 26
#define MOTOR_A_PIN2 13
#define MOTOR_B_PIN1 14
#define MOTOR_B_PIN2 27
#define LINE_SENSOR_PIN 23
#define SERVO_RADAR_IZQUIERDO_PIN 5
#define SERVO_RADAR_DERECHO_PIN 18

// Variables LIDAR
const int numSensores = 3;                              // Número de sensores VL53L0X
const int xshut_pins[numSensores] = {25,33,32};         // Pines XSHUT 
const int Umbral = 1000;                                // Distancia en mm para considerar detección
unsigned long lastRead = 0;                             // Tiempo desde la ultima lectura de uno de los sensores (millis)
int ultimaDistancia[numSensores] = {9000,9000,9000};    // Array para almacenar las últimas distancias leídas de cada sensor
int posicionServos;                                     // Posición actual del servo (0 a 180 grados)
int arrayArcoIzquierda[18];                             // Array para almacenar las distancias del arco izquierdo
int arrayArcoDerecha[18];                               // Array para almacenar las distancias del arco derecho

// Constantes globales
#define TIEMPO_ESPERA 3000
#define RESTAR_A_ESPERA 60
#define DELAY_SERVOS 100

//Variables globales
int tiempoGiro180 = 1000;           // Tiempo estimado para un giro de 180 grados, ajustar según pruebas

// Objetos 
VL53L0X sensor[numSensores];        // Array de objetos sensor para cada VL53L0X
Servo servoDerecho;
Servo servoIzquierdo;

// setup
void setup(){
    // com serial
    Serial.begin(115200);                // Puerto serial a 115200
    Wire.begin(21,22);                   // Inicia la comunicación I2C en el ESP32, los pines SDA y SCL son 21 y 22 respectivamente

    // Configuración de los sensores VL53L0X
    for (int i = 0; i < numSensores; i++) pinMode(xshut_pins[i], OUTPUT), digitalWrite(xshut_pins[i], LOW);     // Apaga todos los sensores y ponemos los pines como salida

    for (int i = 0; i < numSensores; i++) {         // Enciende cada sensor uno por uno, asigna una dirección única y lo inicia
        delay(10);
        digitalWrite(xshut_pins[i], HIGH);
        delay(10);

        sensor[i].init();                // IMPORTANTE: init antes de setAddress
        sensor[i].setAddress(0x30 + i);
        sensor[i].startContinuous();
    }

    //pines
    pinMode(LED_PIN, OUTPUT);
    pinMode(MOTOR_A_PIN1, OUTPUT);
    pinMode(MOTOR_A_PIN2, OUTPUT);
    pinMode(MOTOR_B_PIN1, OUTPUT);
    pinMode(MOTOR_B_PIN2, OUTPUT);
    pinMode(LINE_SENSOR_PIN, INPUT);

    // Servos
    servoDerecho.setPeriodHertz(50);
    servoDerecho.attach(SERVO_RADAR_DERECHO_PIN, 500, 2400);
    servoIzquierdo.setPeriodHertz(50);
    servoIzquierdo.attach(SERVO_RADAR_IZQUIERDO_PIN, 500, 2400);
    
    // Delay normativo
    delay(TIEMPO_ESPERA - RESTAR_A_ESPERA);

    // Reposicionar servos
    servoDerecho.write(0);   // Posición central para el servo derecho
    servoIzquierdo.write(180); // Posición central para el servo izquierdo
    posicionServos = 0;      // Actualizamos la variable de posición de los servos
}

// loop
void loop(){
    servoDerecho.write(0);   // Posición central para el servo derecho
    servoIzquierdo.write(180); // Posición central para el servo izquierdo
    delay(2000);                 // Espera un momento para que los servos se posicionen
    servoDerecho.write(180);   // Posición central para el servo derecho
    servoIzquierdo.write(0); // Posición central para el servo izquierdo
    delay(2000);                 // Espera un momento para que los servos se posicionen
}
