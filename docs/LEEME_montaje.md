# Control de acceso y confort térmico (Arduino Mega 2560)

## 1. Cargar en Wokwi
1. Crea un proyecto nuevo de Arduino Mega.
2. Con el botón "+" del diagrama agrega dos "Custom Chip" en C, llamados exactamente `hall` y `ventilador`.
3. Pega el contenido de `hall.chip.json/.c` y `ventilador.chip.json/.c`.
4. Crea los archivos `.h` y `.cpp` y pega `sketch.ino`, `diagram.json` y `libraries.txt`.
5. `StateMachineLib.h` y `.cpp` (versión 1.1.0 de Luis Llamas) van dentro del proyecto; no la agregues en `libraries.txt`.

## 2. Usar la simulación
| Usuario | Tarjeta del lector | Clave inicial | Horario (supuesto) |
|---|---|---|---|
| Gerente | Azul | 1234 | 24 h |
| Operario | Verde | 2345 | 06:00-18:00 |
| Seguridad | Amarilla | 3456 | 24 h |

La tarjeta roja sirve como tarjeta desconocida.

Teclas: `#` acepta, `*` borra, `D` cancela. En reposo `B` + tarjeta registra una salida.
El gerente, durante OPEN, pulsa `A` para administrar (tarjetas, perfiles, activar/desactivar, hora).

## 3. Pruebas
| # | Acción | Resultado esperado |
|---|---|---|
| 1 | Al iniciar, `0900#` | IDLE 09:00 |
| 2 | Tarjeta verde + `2345#` | OPEN, LED verde, pitido, 8 s y vuelve a IDLE |
| 3 | Repetir hasta el 4.º uso | Pide clave nueva dos veces |
| 4 | Escribir la clave anterior como nueva | "Clave ya usada" |
| 5 | Tres fallos | Bloqueo 30 s, LED rojo, sonido |
| 6 | Control del Hall en 0, en reposo | Alarma de intrusión |
| 7 | Puerta abierta al terminar OPEN | Alarma |
| 8 | Hora 23:00 y tarjeta verde | "Fuera de horario" |
| 9 | DHT a 30 °C | PMV sube y el ventilador gira |
| 10 | DHT a 18 °C | Ventilador apagado (mínimo 10 s entre cambios) |

Si el ventilador gira cuando la LCD dice `V:OFF`, invierte `RELE_NIVEL_ON` en `config.h`.

## 4. Pines
| Componente | Pin componente | Mega | Protoboard |
|---|---|---|---|
| LCD | RS, E, D4, D5, D6, D7 | 12, 11, 5, 4, 3, 2 | 1 (columnas 5-20, fila b) |
| LCD | VSS, RW, K a GND; VDD y A a 5V; V0 al potenciómetro | | 1 |
| Teclado | R1-R4 / C1-C4 | 23, 25, 27, 29 / 31, 33, 35, 37 | externo |
| RFID | SDA, SCK, MOSI, MISO, RST | 53, 52, 51, 50, 49 | externo |
| RFID | 3.3V (nunca 5V), GND | 3.3V, GND | |
| LED RGB | R, G, B (220 Ω) | 7, 6, 13 | 1 |
| Buzzer | señal | 8 | 1 |
| Relé | IN | 41 | 2 |
| Hall (montaje real, HW-509) | AO (DO sin usar) | A1 | 2 |
| Hall (solo simulación) | OUT | 43 | 2 |
| DHT11 (DHT22 en Wokwi) | datos | 47 | 2 |
| Sensor de luz | AO | A0 | 2 |
| Reservado: sensor analógico de temperatura | señal | A2 | 2 |

El orden físico de pines de tus módulos puede ser distinto al de Wokwi: guíate por los rótulos.
En el montaje real, si tu LCD no trae resistencia para la luz de fondo, pon 220 Ω en serie con A.

Ventilador (montaje real): fuente (+) a COM, NO al cable rojo, cable negro a fuente (-).
La fuente debe tener el voltaje del ventilador. No la conectes al pin 5V del Mega.

### Cambios del montaje real (1 dic)
- Hall: se lee por AO en A1 porque la salida DO no conmutó con el imán. Reposo medido 524; con imán, cerca de 700.
- Sensor analógico reservado: pasa de A1 a A2.
- Relé HW-482: se activa en HIGH. Ventilador 12 V / 130 mA con fuente externa.
- RFID (versión 0xB2): antena a ganancia máxima y reinicio cada 2 s.

## 5. Control térmico
- PMV de Fanger (ISO 7730). Se miden temperatura y humedad.
- Supuestos: temperatura radiante igual a la del aire, aire 0,1 m/s, ropa 0,7 clo.
- Actividad (met): gerente 1,2; coordinador 1,2; operario 1,6; seguridad 1,4.
- Enciende si PMV >= umbral del perfil, menos 0,1 por cada ocupante adicional; apaga 0,3 por debajo.
- Oficina vacía: umbral 1,0. No hay calefactor, así que el frío solo se informa.
- La luz se mide y se muestra; no entra en el PMV.

## 6. Supuestos que debes confirmar
Horarios, asignación de los 3 perfiles, tiempos (`config.h`) y umbrales no vienen en los documentos.

## 7. Plan hasta el 3 de diciembre
- 1 dic: Wokwi funcionando; montaje de alimentación, LCD, DHT11, luz, Hall.
- 2 dic: RFID, teclado, RGB, buzzer, relé y ventilador; integración y fotos.
- 3 dic: pruebas, informe, Doxygen, GitHub.

Reparto sugerido: A acceso (RFID, teclado, EEPROM); B ambiente (sensores, PMV, ventilador);
C montaje, informe y repositorio. Los tres deben poder explicar la FSM y las tareas.
