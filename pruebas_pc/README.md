# Pruebas del software en computador

`main.cpp` ejecuta el programa de `simulacion_wokwi/` sobre un computador, con la placa
reemplazada por funciones simuladas (cabeceras `Arduino.h`, `Keypad.h`, `MFRC522.h`, etc.).
Comprueba 28 casos: clave errada, bloqueo, cambio de clave, intrusion, salida, hora de
administrador, franja horaria, ventilador y persistencia en una EEPROM simulada.

**No son pruebas del montaje fisico.** Esas estan en el informe (`docs/informe/`).

## Ejecutar
Necesita `g++` y la libreria AsyncTaskLib (Luis Llamas) en esta carpeta. Desde la raiz del repositorio:

```bash
mkdir -p /tmp/pc && cp pruebas_pc/* /tmp/pc/ && cp simulacion_wokwi/*.cpp simulacion_wokwi/*.h /tmp/pc/
cp simulacion_wokwi/sketch.ino /tmp/pc/sketch.cpp
cp <ruta>/AsyncTaskLib.cpp <ruta>/AsyncTaskLib.h /tmp/pc/
cd /tmp/pc && g++ -DARDUINO=10819 -std=gnu++11 -w -I. main.cpp reloj.cpp usuarios.cpp pmv.cpp \
  ambiente.cpp interfaz.cpp AsyncTaskLib.cpp StateMachineLib.cpp -o sim -lm && ./sim
```
La ultima linea debe decir `fallas: 0`.
