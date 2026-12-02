#pragma once
extern int CARD; extern uint8_t UID[4];
struct MFRC522{struct{uint8_t uidByte[10];uint8_t size;}uid; MFRC522(int,int){} void PCD_Init(){} void PICC_HaltA(){}
 bool PICC_IsNewCardPresent(){return CARD;} bool PICC_ReadCardSerial(){CARD=0;memcpy(uid.uidByte,UID,4);uid.size=4;return true;}};
