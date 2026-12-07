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
bool debugging = true;
bool visualizadorPython = false;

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
const int scans = 9;                                    // Número de escaneos para cada lado del LIDAR
const int numSensores = 3;                              // Número de sensores VL53L0X
const int xshut_pins[numSensores] = {25,33,32};         // Pines XSHUT 
const int Umbral = 400;                                 // Distancia en mm para considerar detección
unsigned long lastRead = 0;                             // Tiempo desde la ultima lectura de uno de los sensores (millis)
int ultimaDistancia[numSensores] = {9000,9000,9000};    // Array para almacenar las últimas distancias leídas de cada sensor
int arrayArcoIzquierda[scans];                          // Array para almacenar las distancias del arco izquierdo
int arrayArcoDerecha[scans];                            // Array para almacenar las distancias del arco derecho

// Constantes globales
#define TIEMPO_ESPERA 3000
#define RESTAR_A_ESPERA 60
#define DELAY_SERVOS 50

//Variables globales
int tiempoGiro180 = 200;           // Tiempo estimado para un giro de 180 grados, ajustar según pruebas
int tiempoGiro90 = 125;            // Tiempo estimado para un giro de 90 grados, ajustar según pruebas
int posServoDerecho = 0;              // Posición actual del servo derecho
int posServoIzquierdo = 180;          // Posición actual del servo izquierdo
bool posicionServos = true;
int avanzeLento = 128;              // Valor de PWM para velocidad lenta (0-255)
int delayGiro = 100;              // Tiempo de espera después de realizar un giro para permitir que se complete antes de la siguiente acción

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

    for (int i = 0; i < numSensores; i++) {
        delay(10);
        digitalWrite(xshut_pins[i], HIGH);
        delay(10);

        sensor[i].init();
        sensor[i].setAddress(0x30 + i);
        sensor[i].setTimeout(50);

        sensor[i].setMeasurementTimingBudget(30000);  // velocidad/precisión balance
        sensor[i].startContinuous(i * 10);            // desfase entre sensores
    }

    //pines
    pinMode(LED_PIN, OUTPUT);
    pinMode(MOTOR_A_PIN2, OUTPUT);
    pinMode(MOTOR_A_PIN1, OUTPUT);
    pinMode(MOTOR_B_PIN2, OUTPUT);
    pinMode(MOTOR_B_PIN1, OUTPUT);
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
    servoIzquierdo.write(180); // Posición inicial para el servo izquierdo

    cazaInicial(); // Función para realizar la caza inicial
}

// loop
void loop(){
    servoDerecho.write(90);
    servoIzquierdo.write(90);
    unsigned long inicioMillis = millis();

    while (millis() - inicioMillis < 5000) {
        detectar_todos_TOF();
         if (ultimaDistancia[1] < Umbral+50) { // Si el sensor central detecta algo
            if (debugging == true) {
                Serial.println("Objeto detectado por el sensor central");
            }
            hyperFocus();
        } else if (ultimaDistancia[0] < Umbral) { // Si el sensor izquierdo detecta algo
            if (debugging == true) {
                Serial.println("Objeto detectado por el sensor izquierdo");
            }
            giro90izquierda();
            delay(delayGiro); // Pequeña pausa para permitir que el giro se complete antes
            hyperFocus();
        } else if (ultimaDistancia[2] < Umbral) { // Si el sensor derecho detecta algo
            if (debugging == true) {
                Serial.println("Objeto detectado por el sensor derecho");
            }
            giro90derecha();
            delay(delayGiro); // Pequeña pausa para permitir que el giro se complete antes
            hyperFocus();
        } 

        else {
        
        }
    }
}

// DEBUGGING 
void cazaInicial(){    // Función para realizar la caza inicial, gira 180 grados y avanza un poco
    unsigned long inicioMillis = millis();
    giro90izquierda();
    delay(300);
    while (millis() - inicioMillis < 15000) {
        hyperFocus();
    }
}

void visualizarPython(){    // Envia datos de sensores con el protocolo para python
    if (visualizadorPython == true){
            
        for (int i = 0; i < scans; i++) {
            Serial.print(arrayArcoIzquierda[i]);
            Serial.print(",");
        }
        Serial.print("IZQ,");
        
        for (int i = 0; i < scans; i++) {
                Serial.print(arrayArcoDerecha[i]);
                Serial.print(",");
        }
        Serial.print("DER,");

        Serial.print(ultimaDistancia[1]);
        Serial.println(",CENTRO,");
        delay(100);
    }
}

// SENSORES
bool detectarLinea(){          // Lee el sensor de línea y devuelve true si detecta una línea (LOW) o false si no detecta nada (HIGH) 
    int sensorValue = digitalRead(LINE_SENSOR_PIN);
    if(sensorValue == LOW){
        return true;
    } 
    else {
        return false;
    }
    Serial.println();
}

void radar(){
    int posServoIzquierdo = 180; // Posición inicial del servo izquierdo para el barrido
    int posServoDerecho = 0; // Posición inicial del servo derecho para el barrido
    delay(100); // Espera un momento antes de comenzar el barrido
    for (int i = 0; i < scans; i++) {
        
        detectar_todos_TOF(); // Actualiza las distancias de los sensores
        arrayArcoIzquierda[i] = ultimaDistancia[0]; // Almacena la distancia medida por el sensor izquierdo en el array
        arrayArcoDerecha[i] = ultimaDistancia[2]; // Almacena la distancia medida por el sensor derecho en el array

        anomalia(); // detectar objetos
        
        servoIzquierdo.write(posServoIzquierdo); // Mueve el servo a la posición calculada
        posServoIzquierdo = posServoIzquierdo - 20; // Calcula la nueva posición del servo izquierdo para el barrido
        servoDerecho.write(posServoDerecho); // Mueve el servo a la posición calculada
        posServoDerecho = posServoDerecho + 20; // Calcula la nueva posición del servo derecho para el barrido
        delay(DELAY_SERVOS); // Espera un tiempo para que el servo se mueva
        
        //Serial.println("Sensor izquierdo, posición servo: " + String(posServoIzquierdo) + ", distancia: " + String(ultimaDistancia[0])); // Imprime la distancia medida por el sensor izquierdo para debugging
    }
    visualizarPython();
}

void anomalia(){            // detectar objetos

}

void detectar_todos_TOF() {         
    for (int i = 0; i < numSensores; i++) {

        int distancia = sensor[i].readRangeContinuousMillimeters();

        // fallo de lectura
        if (sensor[i].timeoutOccurred() || distancia == 0) {
            distancia = ultimaDistancia[i];
        }

        ultimaDistancia[i] = distancia;

        if (debugging) {
            Serial.print(distancia);
            Serial.print("\t");
        }
    }

    if (debugging) Serial.println();
}

// COMBATE
void hyperFocus(){          // quedarse quieto y observar con el sensor central y los sensores laterales complementan los flancos de manera estatica
    // Sensores laterales hacia delante
    servoIzquierdo.write(150);
    servoDerecho.write(30);

    // leer sensores
    detectar_todos_TOF();

    // Analizar datos y decidir acción
    if (ultimaDistancia[1] < Umbral) { // Si el sensor central detecta algo
        if (debugging == true) {
            Serial.println("Objeto detectado por el sensor central");
        }
        
        avanzarHaciaObjeto();
    } 
    else if (ultimaDistancia[0] < Umbral) { // Si el sensor izquierdo detecta algo
        if (debugging == true) {
            Serial.println("Objeto detectado por el sensor izquierdo");
        }
        giro7izquierda();
        delay(delayGiro); // Pequeña pausa para permitir que el giro se complete antes de la siguiente lectura

    } 
    else if (ultimaDistancia[2] < Umbral) { // Si el sensor derecho detecta algo
        if (debugging == true) {
            Serial.println("Objeto detectado por el sensor derecho");
        }
        giro7derecha();
        delay(delayGiro); // Pequeña pausa para permitir que el giro se complete antes de la siguiente lectura
    } 
    else {
        
    }

}

void avanzarHaciaObjeto(){    // Avanzar hacia el objeto detectado por el sensor central

    bool linea = detectarLinea(); // Verificar si se detecta la línea antes de avanzar

    if (debugging == true) {
        Serial.println("Avanzando hacia el objeto detectado por el sensor central"); 
    }

    detectar_todos_TOF(); // Actualizar las distancias de los sensores antes de avanzar
    avanzarLento(); // Comenzar a avanzar hacia el objeto
    delay(200); // Avanzar un poco antes de verificar la línea nuevamente

    if (ultimaDistancia[1] < 300) { // Verificar si el objeto sigue detectado por el sensor central antes de avanzar
        while (!linea) { // Continuar avanzando mientras no se detecte la línea

            avanzar();
            linea = detectarLinea(); // Verificar continuamente si se detecta la línea

            if (debugging == true) {
                Serial.println("Estocada"); // Imprimir mensaje de avance para debugging
            }

            detectar_todos_TOF(); // Actualizar las distancias de los sensores durante el avance

             if (ultimaDistancia[1] >= 300) { // Si el objeto ya no se detecta por el sensor central, detenerse
                if (debugging == true) {
                    Serial.println("Objeto perdido, deteniendo avance"); // Imprimir mensaje de detención para debugging
                }
                break; // Salir del bucle si el objeto ya no se detecta
            } 
        }
    }

    detener();
}

// MANIOBRA TEMPORALIZADA

void giro180(){
    girarDerecha();
    delay(tiempoGiro180);
    detener();
}

void giro90derecha(){
    girarDerecha();
    delay(tiempoGiro90);
    detener();
}

void giro90izquierda(){
    girarIzquierda();
    delay(tiempoGiro90);
    detener();
}

void giro45derecha(){
    girarDerecha();
    delay(tiempoGiro180 / 2);
    detener();
}

void giro45izquierda(){
    girarIzquierda();
    delay(tiempoGiro180 / 2);
    detener();
}

void giro15derecha(){
    girarDerecha();
    delay(tiempoGiro180 / 4);
    detener();
}

void giro15izquierda(){
    girarIzquierda();
    delay(tiempoGiro180 / 4);
    detener();
}

void giro7derecha(){
    girarDerecha();
    delay(tiempoGiro180 / 8);
    detener();
}

void giro7izquierda(){
    girarIzquierda();
    delay(tiempoGiro180 / 8);
    detener();
}

// MANIOBRA BASICA

void detener(){
    analogWrite(MOTOR_A_PIN1, 255);
    analogWrite(MOTOR_A_PIN2, 255);
    analogWrite(MOTOR_B_PIN1, 255);
    analogWrite(MOTOR_B_PIN2, 255);
}

void avanzar(){
    analogWrite(MOTOR_A_PIN1, 0);
    analogWrite(MOTOR_A_PIN2, 255); // Valor de PWM para velocidad máxima
    analogWrite(MOTOR_B_PIN1, 0);
    analogWrite(MOTOR_B_PIN2, 255); // Valor de PWM para velocidad máxima
}

void avanzarLento(){
    analogWrite(MOTOR_A_PIN1, 0);
    analogWrite(MOTOR_A_PIN2, avanzeLento); // Valor de PWM para velocidad lenta
    analogWrite(MOTOR_B_PIN1, 0);
    analogWrite(MOTOR_B_PIN2, avanzeLento); // Valor de PWM para velocidad lenta
}

void retroceder(){
    analogWrite(MOTOR_A_PIN1, 255);
    analogWrite(MOTOR_A_PIN2, 0);
    analogWrite(MOTOR_B_PIN1, 255);
    analogWrite(MOTOR_B_PIN2, 0);
}

void girarDerecha(){
    analogWrite(MOTOR_A_PIN1, 0);
    analogWrite(MOTOR_A_PIN2, 255);
    analogWrite(MOTOR_B_PIN1, 255);
    analogWrite(MOTOR_B_PIN2, 0);
}

void girarIzquierda(){
    analogWrite(MOTOR_A_PIN1, 255);
    analogWrite(MOTOR_A_PIN2, 0);
    analogWrite(MOTOR_B_PIN1, 0);
    analogWrite(MOTOR_B_PIN2, 255);
}