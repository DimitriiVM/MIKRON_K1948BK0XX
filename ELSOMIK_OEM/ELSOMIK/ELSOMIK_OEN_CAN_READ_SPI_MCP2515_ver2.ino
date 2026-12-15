/*
SOM чип ELSOMIK OEM
Почта i.x.c.o.n@yandex.ru
Автор Дмитрий Витальевич Мельник
Рекомендации искать https://github.com/MikronMIK32/mik32-examples
*/

#define VERSION "0.2"       //Версия  пакета
#define UART Serial         //На первом сериале UART и USB
#define RS485 Serial1       //Второй  сериал как RS485
#define BOUD_UART 115200    //Скорость передачи  данных
#define BOUD_RS485 115200   //Скорость передачи  данных
#define TIMEOUT_UART 20     //Таймаут ожидания данных
#define TIMEOUT_RS485 20    //Таймаут ожидания данных
#define SIZEBUF 64          //Размер массива для UART, RS485
//bitrate - bit rate in bits per seconds (bps) (1000E3, 500E3, 250E3, 200E3, 125E3, 100E3, 80E3, 50E3, 40E3, 20E3, 10E3, 5E3)
#define BITRATE 500E3
#define CS_CAN_PIN 23    //P1_7
#define CS_CAN_INT 22    //P1_6
#define FREQUENCY 10E6
#define CLOCKFREQUENCY 8E6    //8E6, 16E6

#include "mik32_hal_wdt.h"
#include <SPI.h>
#include <CAN.h>

WDT_HandleTypeDef hwdt;
char msgbuf[SIZEBUF];
uint32_t timer0 = 0;

void can_read(){
  int packetSize = CAN.parsePacket();
  if (packetSize || CAN.packetId() != -1) {
    // received a packet
    UART.print("Received ");
    if (CAN.packetExtended()) {
      UART.print("extended ");
    }
    if (CAN.packetRtr()) {
      // Remote transmission request, packet contains no data
      UART.print("RTR ");
    }
    UART.print("packet with id 0x");
    UART.print(CAN.packetId(), HEX);
    if (CAN.packetRtr()) {
      UART.print(" and requested length ");
      UART.println(CAN.packetDlc());
    } else {
      UART.print(" and length ");
      UART.println(packetSize);
      // only print packet data for non-RTR packets
      while (CAN.available()){
        UART.print("0x");
        uint8_t d_can = CAN.read();
        UART.print(d_can, HEX);
        UART.print(" ");
        //UART.print((char)CAN.read());
      }
      UART.println();
    }
    UART.println();
  }
}

void WDT_Init()
{
    hwdt.Instance = WDT;
    hwdt.Init.Clock = HAL_WDT_OSC32K;
    hwdt.Init.ReloadMs = 200;
    if (HAL_WDT_Init(&hwdt, WDT_TIMEOUT_DEFAULT) != HAL_OK)
    {
      UART.println("ERROR: HAL_WDT_Init");
    }
}

void readdata(char msg[], int dataSource){ 
/*Переменные массив данных, си строка, источник получения  данных 0-UART, 1-RS485*/
  char buf[64];
  if(strncmp(msg, "VERSION", 7)==0)
  {    
    snprintf(buf, sizeof(buf), "VERSION:%s\r\n", VERSION);
    senddata(buf, dataSource);    
  }
  else if(strncmp(msg, "RESET", 5)==0){
    snprintf(buf, sizeof(buf), "RESET OK\r\n");
    senddata(buf, dataSource); 
    /* Запуск таймера WDT */
    HAL_WDT_Start(&hwdt, WDT_TIMEOUT_DEFAULT);
    /* Сбросить значение WDT */
    HAL_WDT_Refresh(&hwdt, WDT_TIMEOUT_DEFAULT);
    while (1){
    }
  }
}

void senddata(char msg[], int dataSource){
/*Отправлка реультата на полученный запрос в тот юарт с которого пришол запрос*/
  if(dataSource == 0){
    UART.print(msg);
  }
  else if(dataSource == 1){
    RS485.print(msg);
  }
}

void conf(){
  //Первичная конфигурация  платы  при  запуске, всю перефирию описывать тут
  UART.begin(BOUD_UART);
  UART.setTimeout(TIMEOUT_UART);
  RS485.begin(BOUD_RS485);
  RS485.setTimeout(TIMEOUT_RS485);
  WDT_Init();

  CAN.setSPIFrequency(FREQUENCY);           //10E6
  CAN.setClockFrequency(CLOCKFREQUENCY);    //8E6, 16E6
  CAN.setPins(CS_CAN_PIN, CS_CAN_INT);
  CAN.begin(BITRATE);

  UART.println("USB init...");
}

void setup(){
  conf();     //Первичная конфигураци при старте чипа
}

void loop(){
  if(UART.available()){
    UART.readBytes(msgbuf, SIZEBUF);
    readdata(msgbuf, 0);  //0 значит  данные пришли с UART/USB
  }
  if(RS485.available()){
    RS485.readBytes(msgbuf, SIZEBUF);
    readdata(msgbuf, 1);  //1 значит  данные пришли с 2 SERIAL это RS485
  }
  if(CAN.parsePacket() > 0){
    can_read();
  }
}
