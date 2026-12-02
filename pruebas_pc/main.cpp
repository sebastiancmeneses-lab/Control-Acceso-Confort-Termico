#include "Arduino.h"
#include <assert.h>
unsigned long T=0xFFFFFFFF-20000; /* fuerza el desbordamiento de millis */
int PINV[80], AN=500, ROW, CARD; char LCD[2][17], KEY; uint8_t UID[4], EE[4096]; float TEMP=22,HUM=60;
#include "sketch.cpp"
void run(unsigned ms){for(unsigned i=0;i<ms;i++){T++;loop();}}
void keys(const char*s){for(;*s;s++){KEY=*s;run(40);}}
void card(int n){const uint8_t c[4][4]={{1,2,3,4},{0x11,0x22,0x33,0x44},{0x55,0x66,0x77,0x88},{9,9,9,9}};memcpy(UID,c[n],4);CARD=1;run(300);}
void door(bool open){PINV[PIN_HALL]=open?HIGH:LOW;run(400);}
int fails=0;
void check(const char*what,int st){bool ok=fsm.GetState()==st;fails+=!ok;printf("%s %-42s |%s|%s|\n",ok?"OK  ":"FALLA",what,LCD[0],LCD[1]);}
int main(){
 PINV[PIN_HALL]=LOW; setup(); run(500); check("arranque pide hora",ST_HORA);
 keys("0900#"); run(300); check("hora fijada",ST_IDLE);
 card(1); check("operario pide clave",ST_PIN);
 keys("23"); run(300); check("clave enmascarada",ST_PIN);
 keys("45#"); run(100); check("acceso correcto",ST_OPEN);
 door(true); check("puerta abierta durante OPEN",ST_OPEN); door(false);
 run(9000); check("retorna solo a IDLE",ST_IDLE);
 for(int i=0;i<2;i++){card(1);keys("2345#");run(9000);}
 card(1);keys("2345#");run(300); check("cuarto uso exige clave nueva",ST_PIN_NUEVO);
 keys("2345#2345#");run(100); check("rechaza clave repetida",ST_PIN_NUEVO);
 keys("7788#7788#");run(100); check("clave nueva aceptada",ST_OPEN); run(9000);
 card(3); check("tarjeta desconocida (1)",ST_ERR); run(3000);
 card(1);keys("0000#");run(100); check("clave errada (2)",ST_ERR); run(3000);
 card(1);keys("0000#");run(100); check("tercer fallo bloquea",ST_BLOQUEO);
 card(1); check("bloqueado ignora tarjetas",ST_BLOQUEO); run(31000); check("fin del bloqueo",ST_IDLE);
 door(true); check("intrusion",ST_ALARMA); run(16000); check("sigue en alarma si sigue abierta",ST_ALARMA);
 door(false); run(200); check("cierra y vuelve",ST_IDLE);
 card(1);keys("7788#");door(true);run(9000); check("puerta dejada abierta",ST_ALARMA); door(false);run(16000);check("recupera",ST_IDLE);
 keys("B");card(1); check("salida con B + tarjeta",ST_OPEN); run(9000);
 card(0);keys("1234#");keys("A");run(100); check("gerente entra a administrar",ST_ADMIN);
 keys("4");keys("2300#");run(100);keys("D");run(100); check("cambia hora y sale",ST_IDLE);
 card(1); check("operario fuera de horario",ST_ERR); run(3000);
 TEMP=30; run(15000); check("calor",ST_IDLE); printf("%s ventilador con 30 C\n",PINV[PIN_RELE]==HIGH?"OK  ":"FALLA"); fails+=PINV[PIN_RELE]!=HIGH;
 TEMP=18; run(15000); printf("%s ventilador apagado con 18 C\n",PINV[PIN_RELE]==LOW?"OK  ":"FALLA"); fails+=PINV[PIN_RELE]!=LOW;
 /* EEPROM persiste */
 usuariosIniciar(); printf("%s clave persistida\n",strcmp(usuario(1).pin,"7788")==0?"OK  ":"FALLA");
 printf("fallas: %d\n",fails); return fails;}
