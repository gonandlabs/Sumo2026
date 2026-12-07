import numpy as np
import matplotlib.pyplot as plt
import subprocess
import serial

print("Iniciando visualizador de radar")
# Configurar la conexión serial (ajusta el puerto según tu configuración)
ser = serial.Serial('COM4', 115200)  # Reemplaza 'COM3' con el puerto correcto

# Configurar monitoreo en fig 

N = 18
angles = np.linspace(np.pi * 1.5, np.pi / 2, N)

fig = plt.figure()
ax = fig.add_subplot(111, polar=True)
plt.ion()

ax.set_theta_zero_location("S")
ax.set_theta_direction(1)
ax.set_thetamin(90)
ax.set_thetamax(270)
ax.set_ylim(0, 1)

width = np.pi / N
# inicializo con ceros para poder actualizar luego
bars = ax.bar(angles, np.zeros(N), width=width,
              bottom=0.0, color='green',
              edgecolor='black', alpha=0.7)

ax.set_yticklabels([])
ax.set_xticklabels([])
plt.show()

# Recibir datos del puerto serial en un bucle
while True:
    data = ser.readline().decode('utf-8').strip()
    print(f"Datos recibidos: {data}")
                     # lee constantemente
    values = np.array([float(x) for x in data.split(",")])
    if len(values) != N:
        print(f"Error: Se esperaban {N} valores, "
              f"pero se proporcionaron {len(values)}")
        continue
    values = values / np.max(values)   # normalizar
    for bar, val in zip(bars, values):
        bar.set_height(val)
    fig.canvas.draw_idle()
    plt.pause(0.01)                   # deja que matplotlib procese
    