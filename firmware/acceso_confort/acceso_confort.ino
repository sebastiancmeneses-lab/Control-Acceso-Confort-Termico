/**
 * @file acceso_confort.ino
 * @mainpage Control de acceso y confort termico
 *
 * Arduino Mega 2560. Modulos: reloj (millis), usuarios (EEPROM), ambiente
 * (sensores, PMV, ventilador), interfaz (LCD, RGB, buzzer) y este archivo,
 * que contiene la maquina de estados (StateMachineLib) y las tareas
 * (AsyncTaskLib).
 *
 * @dot
 * digraph FSM {
 *   rankdir=TB; compound=true; newrank=true;
 *   nodesep=0.45; ranksep=0.55; splines=true; pad=0.3;
 *   graph [fontname="DejaVu Sans", fontsize=13, labeljust=l, labelloc=b,
 *     label=<<table border="1" cellborder="0" cellspacing="0" cellpadding="5" color="#888888" bgcolor="#fafafa">
 *       <tr><td align="left"><b>Regreso automático a IDLE (evento EV_FIN)</b></td></tr>
 *       <tr><td align="left">ERR: 2,5 s  |  BLOQUEO: 30 s  |  PIN: 15 s o D  |  PIN_NUEVO: 30 s o D  |  OPEN: 8 s  |  ADMIN: 20 s o D</td></tr>
 *       <tr><td align="left"><font color="#b22222">Desde cualquier estado dentro del recuadro rojo, la puerta abierta sin autorización lleva a ALARMA.</font></td></tr>
 *     </table>>];
 *   node [shape=box, style="rounded,filled", fontname="DejaVu Sans", fontsize=14, fillcolor="#ffffff", color="#444444", penwidth=1.4, margin="0.18,0.10"];
 *   edge [fontname="DejaVu Sans", fontsize=12, color="#555555", arrowsize=0.8];
 *
 *   inicio [shape=circle, label="", width=0.2, style=filled, fillcolor="#444444"];
 *   HORA    [label=<<b>HORA</b><br/><font point-size="11">pide la hora</font>>];
 *   ENROLAR [label=<<b>ENROLAR</b><br/><font point-size="11">registra tarjetas</font>>];
 *
 *   subgraph cluster_v {
 *     label="Con la puerta vigilada (Hall)"; style="dashed,rounded"; color="#b22222"; fontcolor="#b22222";
 *     IDLE      [label=<<b>IDLE</b><br/><font point-size="11">reposo</font>>, fillcolor="#fff3b0", penwidth=2];
 *     PIN       [label=<<b>PIN</b><br/><font point-size="11">clave, 15 s</font>>];
 *     PIN_NUEVO [label=<<b>PIN_NUEVO</b><br/><font point-size="11">clave nueva, 30 s</font>>];
 *     OPEN      [label=<<b>OPEN</b><br/><font point-size="11">LED verde, 8 s</font>>, fillcolor="#c9efc9"];
 *     ADMIN     [label=<<b>ADMIN</b><br/><font point-size="11">menú del gerente, 20 s</font>>, fillcolor="#e1d4f5"];
 *     ERR       [label=<<b>ERR</b><br/><font point-size="11">denegado, 2,5 s</font>>, fillcolor="#f8d0d0"];
 *     BLOQUEO   [label=<<b>BLOQUEO</b><br/><font point-size="11">3 fallos, 30 s</font>>, fillcolor="#f8d0d0"];
 *   }
 *   ALARMA [label=<<b>ALARMA</b><br/><font point-size="11">intrusión, mínimo 15 s</font>>, fillcolor="#f4a6a6", color="#b22222", penwidth=2];
 *
 *   inicio -> HORA;
 *   HORA -> IDLE [label="hora ingresada"];
 *   IDLE -> ENROLAR [label="faltan tarjetas", constraint=false];
 *   ENROLAR -> IDLE [label="registro terminado"];
 *   IDLE -> PIN [label="tarjeta válida"];
 *   PIN -> PIN_NUEVO [label="4.º uso"];
 *   PIN -> OPEN [label="clave correcta"];
 *   PIN_NUEVO -> OPEN [label="clave nueva válida"];
 *   IDLE -> OPEN [label="salida (B + tarjeta)"];
 *   OPEN -> ADMIN [label="tecla A (gerente)"];
 *   IDLE -> ERR [label=<tarjeta inactiva o<br/>fuera de horario>];
 *   PIN -> ERR [label="clave errada"];
 *   IDLE -> BLOQUEO [label="3.er fallo"];
 *   PIN -> BLOQUEO [label="3.er intento"];
 *
 *
 *   OPEN -> ALARMA [ltail=cluster_v, label=<puerta abierta<br/>sin autorización>, color="#b22222", fontcolor="#b22222", style=dashed, penwidth=1.6];
 *   ALARMA -> IDLE [label=<puerta cerrada<br/>y 15 s>, color="#b22222", fontcolor="#b22222", constraint=false];
 * }
 * @enddot
 */
#include <AsyncTaskLib.h>
#include <Keypad.h>
#include <MFRC522.h>
#include <SPI.h>
#include "StateMachineLib.h"  // copia local de la version 1.1.0 de Luis Llamas
#include "ambiente.h"
#include "config.h"
#include "interfaz.h"
#include "reloj.h"
#include "usuarios.h"

/** @brief Estados de la FSM. */
enum Estado : uint8_t {
  ST_HORA,       ///< Pide la hora al encender
  ST_ENROLAR,    ///< Registra las tarjetas de los usuarios
  ST_IDLE,       ///< Reposo: espera tarjeta
  ST_PIN,        ///< Espera la clave del usuario
  ST_PIN_NUEVO,  ///< Exige definir una clave nueva
  ST_OPEN,       ///< Cerradura habilitada (LED verde)
  ST_ERR,        ///< Acceso denegado
  ST_BLOQUEO,    ///< Bloqueo temporal tras tres fallos
  ST_ALARMA,     ///< Intrusion o puerta dejada abierta
  ST_ADMIN,      ///< Menu del gerente
  NUM_ESTADOS    ///< Cantidad de estados
};

/** @brief Eventos que disparan transiciones. */
enum Evento : uint8_t {
  EV_NADA,        ///< Sin evento pendiente
  EV_HORA_OK,     ///< Hora ingresada
  EV_ENROLAR,     ///< Faltan tarjetas por registrar
  EV_ENROLADO,    ///< Registro terminado
  EV_TARJETA,     ///< Tarjeta valida en horario: pedir clave
  EV_ACCESO,      ///< Clave correcta o salida autorizada
  EV_CAMBIAR_PIN, ///< Cuarto uso de la clave
  EV_ERROR,       ///< Denegacion que no bloquea
  EV_BLOQUEAR,    ///< Tercer intento fallido
  EV_FIN,         ///< Se agoto el tiempo del estado o se cancelo
  EV_INTRUSION,   ///< Puerta abierta sin autorizacion
  EV_ADMIN        ///< El gerente pidio el menu
};

/** @brief Pasos internos del menu de administrador. */
enum PasoAdmin : uint8_t {
  AD_MENU,     ///< Menu principal
  AD_USUARIO,  ///< Opciones de un usuario
  AD_TARJETA,  ///< Espera una tarjeta nueva
  AD_ROL,      ///< Elige el perfil
  AD_HORA      ///< Ajusta la hora
};

static StateMachine fsm(NUM_ESTADOS, 32);  ///< Maquina de estados (hasta 32 transiciones)
static Evento evento = EV_NADA;            ///< Evento pendiente de procesar

/// Disposicion de las teclas del teclado 4x4
static char filas4x4[4][4] = {
  {'1', '2', '3', 'A'}, {'4', '5', '6', 'B'}, {'7', '8', '9', 'C'}, {'*', '0', '#', 'D'}};
/// Pines de las filas, en el formato que pide Keypad
static byte pinesFilas[4] = {PIN_FILAS[0], PIN_FILAS[1], PIN_FILAS[2], PIN_FILAS[3]};
/// Pines de las columnas, en el formato que pide Keypad
static byte pinesCols[4] = {PIN_COLUMNAS[0], PIN_COLUMNAS[1], PIN_COLUMNAS[2], PIN_COLUMNAS[3]};
/// Teclado matricial
static Keypad teclado(makeKeymap(filas4x4), pinesFilas, pinesCols, 4, 4);
/// Lector RFID RC522
static MFRC522 lector(PIN_RFID_SS, PIN_RFID_RST);

static Temporizador tEstado;           ///< Limite del estado actual
static Temporizador tSalida;           ///< Ventana para registrar una salida
static Temporizador tAviso;            ///< Mensaje breve sobre la pantalla
static char aviso[17] = "";            ///< Texto del mensaje breve
static char entrada[PIN_MAX + 1] = ""; ///< Digitos ingresados
static char primero[PIN_MAX + 1] = ""; ///< Primera captura de la clave nueva
static char motivo[17] = "";           ///< Texto del estado ERR
static int8_t actualU = -1;            ///< Usuario en proceso
static uint8_t intentos = 0;           ///< Fallos acumulados
static uint8_t enrolando = 0;          ///< Puesto que se esta registrando
static bool modoSalida = false;        ///< true si se pulso B para salir
static bool sinUsuarios = false;      ///< Falta registrar las tarjetas
static bool salidaEnCurso = false;     ///< El OPEN actual es una salida
static bool puertaAbierta = false;     ///< Estado confirmado de la puerta
static bool seAbrio = false;           ///< Flanco de apertura pendiente
static PasoAdmin paso = AD_MENU;       ///< Paso actual del menu de administrador
static uint8_t elegido = 0;            ///< Usuario elegido en el menu

/** @brief Muestra un mensaje breve (1,5 s) en la segunda linea de la LCD. */
static void avisar(const char *texto) {
  strncpy(aviso, texto, 16);
  aviso[16] = '\0';
  tAviso.iniciar(1500);
}

/** @brief Borra los digitos escritos. */
static void limpiarEntrada() { entrada[0] = '\0'; }

/** @brief Agrega un digito a la entrada si no se supera @p maximo. */
static void agregarDigito(char c, uint8_t maximo) {
  uint8_t n = strlen(entrada);
  if (n < maximo) { entrada[n] = c; entrada[n + 1] = '\0'; }
}

/** @brief Borra el ultimo digito escrito. */
static void borrarDigito() {
  uint8_t n = strlen(entrada);
  if (n) entrada[n - 1] = '\0';
}

/** @brief Cuenta un intento fallido y decide entre ERR y bloqueo. */
static void fallo(const char *texto) {
  strncpy(motivo, texto, 16);
  motivo[16] = '\0';
  evento = (++intentos >= MAX_INTENTOS) ? EV_BLOQUEAR : EV_ERROR;
}

/** @brief Denegacion que no cuenta como intento (horario, tarjeta inactiva). */
static void denegar(const char *texto) {
  strncpy(motivo, texto, 16);
  motivo[16] = '\0';
  evento = EV_ERROR;
}

/** @return Minutos del dia para "HHMM", o -1 si no es valida. */
static int leerHora(const char *s) {
  if (strlen(s) != 4) return -1;
  int h = (s[0] - '0') * 10 + (s[1] - '0');
  int m = (s[2] - '0') * 10 + (s[3] - '0');
  return (h < 24 && m < 60) ? h * 60 + m : -1;
}

// ---------------------------------------------------------------- Teclado
/** @brief Procesa una tecla dentro del menu de administrador. */
static void teclaAdmin(char k) {
  tEstado.iniciar(T_ADMIN);
  switch (paso) {
    case AD_MENU:
      if (k >= '1' && k <= '3') { elegido = k - '1'; paso = AD_USUARIO; }
      else if (k == '4') { paso = AD_HORA; limpiarEntrada(); }
      else if (k == 'D') evento = EV_FIN;
      break;
    case AD_USUARIO: {
      Usuario &u = usuario(elegido);
      bool propio = (elegido == actualU); // evita quedarse sin administrador
      if (k == 'A') paso = AD_TARJETA;
      else if (k == 'B' && !propio) paso = AD_ROL;
      else if (k == 'C' && !propio) {
        u.activo = !u.activo;
        if (!u.activo) ambientePresencia(elegido, false);
        usuariosGuardar();
        avisar(u.activo ? "Tarjeta activa" : "Tarjeta inactiva");
      } else if (k == 'D') paso = AD_MENU;
      else if (propio && (k == 'B' || k == 'C')) avisar("No en su perfil");
      break;
    }
    case AD_ROL:
      if (k >= '1' && k <= '0' + NUM_ROLES) {
        usuario(elegido).rol = k - '1';
        usuariosGuardar();
        avisar("Perfil guardado");
        paso = AD_MENU;
      } else if (k == 'D') paso = AD_MENU;
      break;
    case AD_HORA:
      if (isdigit(k)) agregarDigito(k, 4);
      else if (k == '*') borrarDigito();
      else if (k == '#') {
        int m = leerHora(entrada);
        if (m >= 0) { relojAjustar(m); avisar("Hora guardada"); paso = AD_MENU; }
        else avisar("Hora invalida");
        limpiarEntrada();
      } else if (k == 'D') paso = AD_MENU;
      break;
    case AD_TARJETA:
      if (k == 'D') paso = AD_MENU;
      break;
  }
}

/** @brief Tarea (10 ms): lee el teclado y actua segun el estado de la FSM. */
static void tareaTeclado() {
  char k = teclado.getKey();
  if (!k) return;
  switch (fsm.GetState()) {
    case ST_ENROLAR:
      // Con 2 tarjetas ya registradas, # deja la tercera para despues
      if (k == '#' && enrolando == NUM_USUARIOS - 1) { sinUsuarios = false; evento = EV_ENROLADO; }
      break;
    case ST_HORA:
      if (isdigit(k)) agregarDigito(k, 4);
      else if (k == '*') borrarDigito();
      else if (k == '#') {
        int m = entrada[0] ? leerHora(entrada) : 8 * 60;
        if (m < 0) { avisar("Hora invalida"); limpiarEntrada(); }
        else { relojAjustar(m); evento = EV_HORA_OK; }
      }
      break;
    case ST_IDLE:
      if (k == 'B') { modoSalida = true; tSalida.iniciar(T_SALIDA); }
      else if (k == 'D') modoSalida = false;
      break;
    case ST_PIN:
      tEstado.iniciar(T_PIN);
      if (isdigit(k)) agregarDigito(k, PIN_MAX);
      else if (k == '*') borrarDigito();
      else if (k == 'D') evento = EV_FIN;
      else if (k == '#') {
        Usuario &u = usuario(actualU);
        if (strcmp(entrada, u.pin) != 0) { fallo("Clave errada"); }
        else {
          intentos = 0;
          if (u.usos < USOS_PARA_CAMBIO) { u.usos++; usuariosGuardar(); }
          evento = (u.usos >= USOS_PARA_CAMBIO) ? EV_CAMBIAR_PIN : EV_ACCESO;
        }
        limpiarEntrada();
      }
      break;
    case ST_PIN_NUEVO:
      if (isdigit(k)) agregarDigito(k, PIN_MAX);
      else if (k == '*') borrarDigito();
      else if (k == 'D') evento = EV_FIN;
      else if (k == '#') {
        if (strlen(entrada) < PIN_MIN) avisar("Minimo 4 digitos");
        else if (!primero[0]) strcpy(primero, entrada);
        else if (strcmp(primero, entrada) != 0) { avisar("No coinciden"); primero[0] = '\0'; }
        else if (!usuarioCambiarPin(actualU, entrada)) { avisar("Clave ya usada"); primero[0] = '\0'; }
        else evento = EV_ACCESO;
        limpiarEntrada();
      }
      break;
    case ST_OPEN:
      if (k == 'A' && !salidaEnCurso && usuario(actualU).rol == 0) evento = EV_ADMIN;
      break;
    case ST_ADMIN:
      teclaAdmin(k);
      break;
  }
}

// ---------------------------------------------------------------- RFID
/** @brief Reacciona a una tarjeta leida segun el estado: registro, asignacion o acceso. */
static void procesarTarjeta(const uint8_t *uid, uint8_t len) {
  uint8_t estado = fsm.GetState();
  if (estado == ST_ENROLAR) {
    if (usuarioAsignarTarjeta(enrolando, uid, len, false)) {
      if (++enrolando >= NUM_USUARIOS) { sinUsuarios = false; evento = EV_ENROLADO; }
      else avisar("Registrada");
    } else avisar("Tarjeta repetida");
  } else if (estado == ST_ADMIN && paso == AD_TARJETA) {
    if (usuarioAsignarTarjeta(elegido, uid, len, true)) {
      ambientePresencia(elegido, false);
      avisar("Tarjeta asignada");
      paso = AD_MENU;
    } else avisar("Tarjeta en uso");
    tEstado.iniciar(T_ADMIN);
  } else if (estado == ST_IDLE) {
    int8_t i = usuarioPorUid(uid, len);
    if (i < 0) { fallo("Tarjeta no valid"); return; }
    actualU = i;
    if (!usuario(i).activo) { denegar("Tarjeta inactiva"); return; }
    if (modoSalida) {            // salir no exige horario ni clave
      ambientePresencia(i, false);
      salidaEnCurso = true;
      evento = EV_ACCESO;
    } else if (!usuarioEnHorario(i, relojMinutos())) {
      denegar("Fuera de horario");
    } else {
      salidaEnCurso = false;
      evento = EV_TARJETA;
    }
  }
}

/** @brief Inicializa el RC522 con la antena a ganancia maxima. */
static void iniciarLector() {
  lector.PCD_Init();
#if !SIMULACION_WOKWI
  lector.PCD_SetAntennaGain(MFRC522::RxGain_max);
#endif
}

/** @brief Tarea (80 ms): busca tarjetas y, en el montaje fisico, reinicia el lector cada 2 s. */
static void tareaLector() {
  if (evento != EV_NADA) return;
  if (!lector.PICC_IsNewCardPresent() || !lector.PICC_ReadCardSerial()) {
#if !SIMULACION_WOKWI
    // El lector del montaje necesita reiniciarse periodicamente
    static unsigned long ultimo = 0;
    if (millis() - ultimo >= 2000) { ultimo = millis(); iniciarLector(); }
#endif
    return;
  }
  procesarTarjeta(lector.uid.uidByte, lector.uid.size);
  lector.PICC_HaltA();
}

// ---------------------------------------------------------------- Puerta y tiempos
static int valorHall = 0;             ///< Ultima lectura analogica del Hall

/** @return true si el sensor Hall indica puerta abierta. */
static bool leerPuertaAbierta() {
#if HALL_ANALOGICO
  static bool abierta = false;
  long suma = 0;
  for (uint8_t i = 0; i < 4; i++) suma += analogRead(PIN_HALL_AO);
  valorHall = suma / 4;
  int cambio = abs(valorHall - HALL_REPOSO);
  if (cambio > HALL_UMBRAL_CERRADA) abierta = false;      // iman presente
  else if (cambio < HALL_UMBRAL_ABIERTA) abierta = true;  // sin iman
  return abierta;
#else
  return digitalRead(PIN_HALL) != HALL_PUERTA_CERRADA;
#endif
}

/** @brief Tarea (50 ms): lee la puerta y confirma el cambio con 3 lecturas iguales. */
static void tareaPuerta() {
  static uint8_t estables = 0;
  bool lectura = leerPuertaAbierta();
  if (lectura == puertaAbierta) { estables = 0; return; }
  if (++estables >= 3) {           // antirrebote de 150 ms
    puertaAbierta = lectura;
    if (puertaAbierta) seAbrio = true;
    estables = 0;
  }
}

/** @brief Genera eventos por intrusion y por vencimiento, y actualiza la FSM. */
static void tareaFsm() {
  uint8_t e = fsm.GetState();
  // No se vigila la puerta hasta terminar el registro de tarjetas
  bool vigilado = !sinUsuarios && (e == ST_IDLE || e == ST_PIN || e == ST_PIN_NUEVO ||
                                   e == ST_ERR || e == ST_BLOQUEO);
  if ((vigilado && puertaAbierta) || (e == ST_ADMIN && seAbrio)) evento = EV_INTRUSION;
  seAbrio = false;

  if (evento == EV_NADA && tEstado.vencido()) {
    switch (e) {
      case ST_PIN: case ST_PIN_NUEVO: case ST_ERR: case ST_BLOQUEO: case ST_ADMIN:
        evento = EV_FIN;
        break;
      case ST_OPEN:
        evento = puertaAbierta ? EV_INTRUSION : EV_FIN; // puerta dejada abierta
        break;
      case ST_ALARMA:
        if (!puertaAbierta) evento = EV_FIN;
        break;
    }
  }
  if (evento == EV_NADA && e == ST_IDLE && sinUsuarios) evento = EV_ENROLAR;
  if (modoSalida && tSalida.vencido()) modoSalida = false;
  if (evento != EV_NADA) {
    if (fsm.Update()) aviso[0] = '\0'; // un aviso no pasa al estado siguiente
    evento = EV_NADA;
  }
}

// ---------------------------------------------------------------- Acciones de entrada
/** @brief Entrada a HORA. */
static void entrarHora()    { limpiarEntrada(); interfazSenal(SENAL_ESPERA); }
/** @brief Entrada a ENROLAR. */
static void entrarEnrolar() { enrolando = 0; interfazSenal(SENAL_ADMIN); }
/** @brief Entrada a IDLE: limpia el estado y deja el LED en reposo. */
static void entrarIdle() {
  limpiarEntrada();
  actualU = -1;
  salidaEnCurso = false;
  modoSalida = false;
  interfazSenal(SENAL_REPOSO);
}
/** @brief Entrada a PIN: inicia el limite de 15 s. */
static void entrarPin() { limpiarEntrada(); tEstado.iniciar(T_PIN); interfazSenal(SENAL_ESPERA); }
/** @brief Entrada a PIN_NUEVO. */
static void entrarPinNuevo() {
  limpiarEntrada();
  primero[0] = '\0';
  tEstado.iniciar(T_PIN_NUEVO);
  interfazSenal(SENAL_ESPERA);
}
/** @brief Entrada a OPEN: registra la presencia y enciende el LED verde. */
static void entrarOpen() {
  if (!salidaEnCurso) ambientePresencia(actualU, true);
  tEstado.iniciar(T_APERTURA);
  interfazSenal(SENAL_ACCESO);
}
/** @brief Entrada a ERR. */
static void entrarErr()     { tEstado.iniciar(T_ERROR); interfazSenal(SENAL_ERROR); }
/** @brief Entrada a BLOQUEO. */
static void entrarBloqueo() { tEstado.iniciar(T_BLOQUEO); interfazSenal(SENAL_BLOQUEO); }
/** @brief Salida de BLOQUEO: reinicia el contador de intentos. */
static void salirBloqueo()  { intentos = 0; }
/** @brief Entrada a ALARMA. */
static void entrarAlarma()  { tEstado.iniciar(T_ALARMA); interfazSenal(SENAL_ALARMA); }
/** @brief Entrada a ADMIN. */
static void entrarAdmin() {
  paso = AD_MENU;
  tEstado.iniciar(T_ADMIN);
  interfazSenal(SENAL_ADMIN);
}

/** @brief Define transiciones y acciones. Compatible con StateMachineLib 1.0 y 1.1. */
static void configurarFsm() {
  fsm.AddTransition(ST_HORA, ST_IDLE,    []() { return evento == EV_HORA_OK; });
  fsm.AddTransition(ST_IDLE, ST_ENROLAR, []() { return evento == EV_ENROLAR; });
  fsm.AddTransition(ST_ENROLAR, ST_IDLE, []() { return evento == EV_ENROLADO; });

  fsm.AddTransition(ST_IDLE, ST_PIN,     []() { return evento == EV_TARJETA; });
  fsm.AddTransition(ST_IDLE, ST_OPEN,    []() { return evento == EV_ACCESO; });
  fsm.AddTransition(ST_IDLE, ST_ERR,     []() { return evento == EV_ERROR; });
  fsm.AddTransition(ST_IDLE, ST_BLOQUEO, []() { return evento == EV_BLOQUEAR; });
  fsm.AddTransition(ST_IDLE, ST_ALARMA,  []() { return evento == EV_INTRUSION; });

  fsm.AddTransition(ST_PIN, ST_OPEN,      []() { return evento == EV_ACCESO; });
  fsm.AddTransition(ST_PIN, ST_PIN_NUEVO, []() { return evento == EV_CAMBIAR_PIN; });
  fsm.AddTransition(ST_PIN, ST_ERR,       []() { return evento == EV_ERROR; });
  fsm.AddTransition(ST_PIN, ST_BLOQUEO,   []() { return evento == EV_BLOQUEAR; });
  fsm.AddTransition(ST_PIN, ST_IDLE,      []() { return evento == EV_FIN; });
  fsm.AddTransition(ST_PIN, ST_ALARMA,    []() { return evento == EV_INTRUSION; });

  fsm.AddTransition(ST_PIN_NUEVO, ST_OPEN,   []() { return evento == EV_ACCESO; });
  fsm.AddTransition(ST_PIN_NUEVO, ST_IDLE,   []() { return evento == EV_FIN; });
  fsm.AddTransition(ST_PIN_NUEVO, ST_ALARMA, []() { return evento == EV_INTRUSION; });

  fsm.AddTransition(ST_OPEN, ST_ADMIN,  []() { return evento == EV_ADMIN; });
  fsm.AddTransition(ST_OPEN, ST_IDLE,   []() { return evento == EV_FIN; });
  fsm.AddTransition(ST_OPEN, ST_ALARMA, []() { return evento == EV_INTRUSION; });

  fsm.AddTransition(ST_ERR, ST_IDLE,       []() { return evento == EV_FIN; });
  fsm.AddTransition(ST_ERR, ST_ALARMA,     []() { return evento == EV_INTRUSION; });
  fsm.AddTransition(ST_BLOQUEO, ST_IDLE,   []() { return evento == EV_FIN; });
  fsm.AddTransition(ST_BLOQUEO, ST_ALARMA, []() { return evento == EV_INTRUSION; });
  fsm.AddTransition(ST_ALARMA, ST_IDLE,    []() { return evento == EV_FIN; });
  fsm.AddTransition(ST_ADMIN, ST_IDLE,     []() { return evento == EV_FIN; });
  fsm.AddTransition(ST_ADMIN, ST_ALARMA,   []() { return evento == EV_INTRUSION; });

  fsm.SetOnEntering(ST_HORA, entrarHora);
  fsm.SetOnEntering(ST_ENROLAR, entrarEnrolar);
  fsm.SetOnEntering(ST_IDLE, entrarIdle);
  fsm.SetOnEntering(ST_PIN, entrarPin);
  fsm.SetOnEntering(ST_PIN_NUEVO, entrarPinNuevo);
  fsm.SetOnEntering(ST_OPEN, entrarOpen);
  fsm.SetOnEntering(ST_ERR, entrarErr);
  fsm.SetOnEntering(ST_BLOQUEO, entrarBloqueo);
  fsm.SetOnLeaving(ST_BLOQUEO, salirBloqueo);
  fsm.SetOnEntering(ST_ALARMA, entrarAlarma);
  fsm.SetOnEntering(ST_ADMIN, entrarAdmin);
}

// ---------------------------------------------------------------- Pantalla
/** @brief Copia en @p destino un asterisco por cada digito escrito. */
static void mascara(char *destino) {
  uint8_t n = strlen(entrada);
  memset(destino, '*', n);
  destino[n] = '\0';
}

/** @brief Tarea (200 ms): arma las dos lineas de la LCD segun el estado. */
static void tareaPantalla() {
  char a[24] = "", b[24] = "", oculto[PIN_MAX + 1];
  mascara(oculto);
  const Ambiente &m = ambiente();
  unsigned int ahora = relojMinutos();

  switch (fsm.GetState()) {
    case ST_HORA:
      strcpy(a, "Hora HHMM y #");
      snprintf(b, sizeof(b), "%s", entrada[0] ? entrada : "(# = 08:00)");
      break;
    case ST_ENROLAR:
      snprintf(a, sizeof(a), "Registro %u de 3", enrolando + 1);
      snprintf(b, sizeof(b), "Tarj: %s", ROLES[usuario(enrolando).rol].nombre);
      if (enrolando == NUM_USUARIOS - 1 && (millis() / 2000) % 2) strcpy(b, "#: despues");
      break;
    case ST_IDLE: {
      uint8_t pagina = (millis() / 3000) % 3;
      snprintf(a, sizeof(a), "IDLE %02u:%02u  P:%u", ahora / 60, ahora % 60, m.ocupantes);
      if (modoSalida) strcpy(b, "SALIDA: tarjeta");
      else if (pagina == 0) strcpy(b, "Acerque tarjeta");
      else if (!m.valido) strcpy(b, "Sin dato del DHT");
      else if (pagina == 1)
        snprintf(b, sizeof(b), "T%dC H%d%% L%u%%", (int)round(m.temperatura),
                 (int)round(m.humedad), m.luz);
      else {
        char p[8];
        dtostrf(m.pmv, 4, 1, p);
        snprintf(b, sizeof(b), "PMV%s V:%s%s", p, m.ventilador ? "ON" : "OFF",
                 m.pmv < -0.5 ? " FR" : "");
      }
      break;
    }
    case ST_PIN:
      snprintf(a, sizeof(a), "%s %us", ROLES[usuario(actualU).rol].nombre, tEstado.restanteSeg());
      snprintf(b, sizeof(b), "Clave: %s", oculto);
      break;
    case ST_PIN_NUEVO:
      snprintf(a, sizeof(a), "%s %us", primero[0] ? "Repita" : "Clave nueva",
               tEstado.restanteSeg());
      snprintf(b, sizeof(b), "> %s", oculto);
      break;
    case ST_OPEN:
      snprintf(a, sizeof(a), "OPEN %us %s", tEstado.restanteSeg(),
               salidaEnCurso ? "salida" : "entre");
      if (!salidaEnCurso && usuario(actualU).rol == 0) strcpy(b, "A: administrar");
      else snprintf(b, sizeof(b), "%s", ROLES[usuario(actualU).rol].nombre);
      break;
    case ST_ERR:
      if (intentos) snprintf(a, sizeof(a), "ERR intento %u/3", intentos);
      else strcpy(a, "ERR denegado");
      strcpy(b, motivo);
      break;
    case ST_BLOQUEO:
      snprintf(a, sizeof(a), "ALR BLOQUEO %us", tEstado.restanteSeg());
      strcpy(b, "3 intentos");
      break;
    case ST_ALARMA:
      snprintf(a, sizeof(a), "ALR INTRUSION %u", tEstado.restanteSeg());
#if HALL_ANALOGICO
      snprintf(b, sizeof(b), "%s H:%d", puertaAbierta ? "Cierre" : "Cerrada", valorHall);
#else
      strcpy(b, puertaAbierta ? "Cierre la puerta" : "Puerta cerrada");
#endif
      break;
    case ST_ADMIN:
      switch (paso) {
        case AD_MENU:    strcpy(a, "ADMIN 1-3:usuar"); strcpy(b, "4:hora D:salir"); break;
        case AD_USUARIO:
          snprintf(a, sizeof(a), "U%u %s %s", elegido + 1, ROLES[usuario(elegido).rol].nombre,
                   usuario(elegido).activo ? "on" : "off");
          strcpy(b, "A:tar B:rol C:on");
          break;
        case AD_TARJETA: strcpy(a, "Acerque tarjeta"); strcpy(b, "D:volver"); break;
        case AD_ROL:     strcpy(a, "1:Geren 2:Coord"); strcpy(b, "3:Opera 4:Segur"); break;
        case AD_HORA:    strcpy(a, "Hora HHMM y #");   strcpy(b, entrada); break;
      }
      break;
  }
  if (aviso[0] && !tAviso.vencido()) strcpy(b, aviso);
  interfazLinea(0, a);
  interfazLinea(1, b);
}

// ---------------------------------------------------------------- Tareas
// Se usa siempre el constructor (intervalo, autoReset, funcion): en AsyncTaskLib
// 1.0.0 el constructor (intervalo, autoReset) ignora el autoReset.
/// Las diez tareas del sistema, con su periodo en milisegundos
static AsyncTask tareas[] = {
  {10,   true, tareaTeclado},
  {80,   true, tareaLector},
  {50,   true, tareaPuerta},
  {20,   true, tareaFsm},
  {2000, true, ambienteLeerDht},
  {500,  true, ambienteLeerAnalogos},
  {1000, true, ambienteControlar},
  {200,  true, tareaPantalla},
  {20,   true, interfazActualizarSenales},
  {100,  true, relojActualizar},
};

/** @brief Inicializa perifericos, carga usuarios, configura la FSM y arranca las tareas. */
void setup() {
  Serial.begin(115200);
  pinMode(PIN_HALL, INPUT_PULLUP);
  interfazIniciar();
  ambienteIniciar();
  SPI.begin();
  iniciarLector();
  sinUsuarios = !usuariosIniciar();
  configurarFsm();
  fsm.SetState(ST_HORA, false, true);
  for (AsyncTask &t : tareas) t.Start();
}

/** @brief Ejecuta el planificador: actualiza cada tarea. */
void loop() {
  for (AsyncTask &t : tareas) t.Update();
}
