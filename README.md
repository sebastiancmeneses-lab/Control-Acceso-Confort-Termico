# Control de acceso y confort térmico (Arduino Mega 2560)

Proyecto de Arquitectura Computacional, Universidad del Cauca (Ingeniería de Sistemas).
Control de acceso con tarjeta RFID y clave por teclado, y ventilación según el PMV (ISO 7730).

**Integrantes:** Sebastian Camilo Meneses Hernandez, Issa Camila Campo Alegria, Sergio Alexander Quiñonez

**Docente:** Fulvio Yesid Vivas Cantero

## Estructura
| Carpeta | Contenido |
|---|---|
| `firmware/acceso_confort/` | Código del montaje físico. Abrir `acceso_confort.ino` con el Arduino IDE. |
| `simulacion_wokwi/` | Versión para Wokwi (`SIMULACION_WOKWI 1`), con los chips del Hall y del ventilador. |
| `pruebas_pc/` | Pruebas del software en computador con hardware simulado (no son pruebas físicas). |
| `docs/` | Doxyfile, documentación generada (`docs/html/index.html`), guía de montaje, informe (`docs/informe/`) y fotos (`docs/fotos/`). |

## Arquitectura
- Máquina de estados con **StateMachineLib** (copia local v1.1.0, Luis Llamas): HORA, ENROLAR, IDLE, PIN, PIN_NUEVO, OPEN, ERR, BLOQUEO, ALARMA, ADMIN.
- Diez tareas con **AsyncTaskLib** (Luis Llamas): teclado, lector, puerta, FSM, DHT, analógicos, control, pantalla, señales y reloj.
- Tiempo con `millis()`, sin RTC ni RTOS. Usuarios y claves en EEPROM.
- Módulos: `usuarios` (perfiles, claves, EEPROM), `ambiente` (sensores y ventilador), `pmv` (cálculo ISO 7730), `interfaz` (LCD, LED RGB, buzzer), `reloj` (hora con millis()), `config.h` (pines y tiempos).

## Librerías (Arduino IDE)
AsyncTaskLib, Keypad, MFRC522, DHT sensor library (con Adafruit Unified Sensor). LiquidCrystal, SPI y EEPROM vienen con el IDE. StateMachineLib va incluida.

## Documentación
La documentación Doxygen ya está generada en `docs/html/index.html`. Para regenerarla: `doxygen docs/Doxyfile` desde la raíz.

El video del funcionamiento del montaje físico está en `docs/video/demo_funcionamiento.mp4`.

## Estado de las pruebas
El informe lista las pruebas hechas en el montaje físico y las que siguen pendientes. Las claves iniciales de prueba son 1234, 2345 y 3456.

## Organización del repositorio
`main` guarda la versión entregada. `develop` integra el trabajo. Cada parte se desarrolló en su rama (`feature/*` y `docs/*`) y se unió con un merge.
