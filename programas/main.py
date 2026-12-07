import numpy as np
import matplotlib.pyplot as plt
import subprocess
import serial

print("Iniciando visualizador de radar")

# variables
test = False
debug = True
puerto = 'COM5'
max_sensor = 600
num_barras = 9

if not test:
    ser = serial.Serial(puerto, 115200)

vision = plt.figure()

axIzq = vision.add_subplot(131, polar=True)
axCen = vision.add_subplot(132, polar=True)
axDer = vision.add_subplot(133, polar=True)

plt.ion()   # modo interactivo

# Configuración de los ejes polares

axIzq.set_theta_zero_location("E",-10)
axIzq.set_theta_direction(-1)
axIzq.set_ylim(0, 1)

axIzq.set_thetamin(270)
axIzq.set_thetamax(90)

axCen.set_theta_zero_location("N")
axCen.set_theta_direction(-1)
axCen.set_ylim(0, 1)

axCen.set_thetamin(-10)
axCen.set_thetamax(10)

axDer.set_theta_zero_location("W",10)
axDer.set_theta_direction(1)
axDer.set_ylim(0, 1)

axDer.set_thetamin(270)
axDer.set_thetamax(90)

# Labeleado de los ejes
axIzq.set_yticklabels([])
axIzq.set_xticklabels([])

axCen.set_yticklabels([])
axCen.set_xticklabels([])

axDer.set_yticklabels([])
axDer.set_xticklabels([])

# Configuración de los límites radiales

ancho_de_barra = np.pi / num_barras

angulos = np.linspace(np.pi * 1.5, np.pi / 2, num_barras)
barrasIzq = axIzq.bar(angulos, np.zeros(num_barras), width=ancho_de_barra, color='green', edgecolor='black', alpha=0.7)
barrasDer = axDer.bar(angulos, np.zeros(num_barras), width=ancho_de_barra, color='green', edgecolor='black', alpha=0.7)
barraCen = axCen.bar(0, 0, width=np.pi/4, color='red', edgecolor='black', alpha=0.7)

plt.show()

# formato de datos que esperamos del serial 9 int, IZQ, 9 int, DER, 1 int, CENTRO
# ejemplo: 120,71,200,120,90,85,72,65,64,IZQ,88,53,59,241,277,310,388,582,605,DER,26,CENTRO,

while True:
    if not test:
        data = ser.readline().decode('utf-8').strip()
        while data == "":
            data = ser.readline().decode('utf-8').strip()
        if debug:
            print(f"Datos recibidos: {data}")
    else:
        data = "120,71,200,120,90,85,72,65,64,IZQ,88,53,59,241,277,310,388,582,605,DER,300,CENTRO,"
        if debug:
            print(f"Datos de prueba: {data}")
    try:
        if not data:
            continue

        partes = data.split(",")
        
        idx_izq = partes.index("IZQ") 
        idx_der = partes.index("DER")
        idx_cen = partes.index("CENTRO")

        valores_izq = np.array([float(x) for x in partes[:idx_izq]])
        valores_der = np.array([float(x) for x in partes[idx_izq + 1:idx_der]])
        valor_cen = float(partes[idx_der + 1:idx_cen][0])

        if valores_izq.size != num_barras or valores_der.size != num_barras:
            raise ValueError(f"Se esperaban {num_barras} valores para IZQ y DER")

        # Limitar valores a máximo
        valores_izq = np.minimum(valores_izq, max_sensor)
        valores_der = np.minimum(valores_der, max_sensor)
        valor_cen = min(valor_cen, max_sensor)

        # Normalización
        valores_izq /= max_sensor
        valores_der /= max_sensor
        valor_cen /= max_sensor  

        # Actualización de las barras
        for barra, val in zip(barrasIzq, valores_izq):
            barra.set_height(val)
        for barra, val in zip(barrasDer, valores_der):
            barra.set_height(val)
        for barra in barraCen:
            barra.set_height(valor_cen)

        vision.canvas.draw_idle()
        plt.pause(0.01)

    except ValueError as e:
        print(f"Error al procesar los datos: {e}")
        continue