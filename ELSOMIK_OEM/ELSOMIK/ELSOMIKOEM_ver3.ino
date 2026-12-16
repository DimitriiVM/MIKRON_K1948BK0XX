/*
SOM чип ELSOMIK OEM
Почта i.x.c.o.n@yandex.ru
Автор Дмитрий Витальевич Мельник
Рекомендации искать https://github.com/MikronMIK32/mik32-examples
*/

#define VERSION "0.3"       //Версия  пакета
#define UART Serial         //На первом сериале UART и USB
#define RS485 Serial1       //Второй  сериал как RS485
#define BOUD_UART 115200    //Скорость передачи  данных
#define BOUD_RS485 115200   //Скорость передачи  данных
#define TIMEOUT_UART 20     //Таймаут ожидания данных
#define TIMEOUT_RS485 20    //Таймаут ожидания данных
#define SIZEBUF 64          //Размер массива для UART, RS485
//bitrate - bit rate in bits per seconds (bps) (1000E3, CAN_500KBPS, 250E3, 200E3, 125E3, 100E3, 80E3, 50E3, 40E3, 20E3, 10E3, 5E3)
#define BITRATE 500E3
#define CS_CAN_PIN 21 //P1_5
#define CS_CAN_INT 20 //P1_4
#define FREQUENCY 10E6
#define CLOCKFREQUENCY 8E6    //8E6, 16E6

#include "mik32_hal_wdt.h"
#include <SPI.h>
#include <CAN.h>

WDT_HandleTypeDef hwdt;
char msgbuf[SIZEBUF];
uint32_t timer0 = 0;
uint32_t timer1 = 0;
uint32_t can_id = 0; //Тут храним айди последнего полученного пакета по кан шине
uint8_t can_dls = 0; //Тут храним размер последнего пакета полученного по кан шине
uint8_t can_data_buf[8]= {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}; //тут храним  последние полученные данные по кан шине.

bool can_send(uint32_t id, uint8_t len, uint8_t *data){
//CAN.beginPacket(0x12); Отправка обычного 11 битового пакета данных
//CAN.beginExtendedPacket(0xabcdef); Отправка расширенного 29 битного пакета (Применяется обычно на промышленных стандартых)
//CAN.write('d'); Отправка байт в поток !Нужно  жестко следить  за ограничением в 8 байт самому!!!!
//CAN.endPacket(); Пакет, готов отправляем
  if(len > 8){//Проверяем длину  пакета, если длина пакета более 8 байт, сразу отправляем ошибку
    return false;
  }
  if(id < 2048){
    uint16_t lit_id = id;
    CAN.beginPacket(lit_id);
  }
  else{
    CAN.beginExtendedPacket(id);
  }
  CAN.write(data, len);
  CAN.endPacket();
  return true;
}

void onReceive(int packetSize){
//uint32_t can_id   //uint8_t can_dls// uint8_t can_data_buf[8]
  if (!CAN.packetRtr()){
    can_id = CAN.packetId();
    can_dls = CAN.packetDlc();
    uint8_t i = 0;
    while (CAN.available()){
        can_data_buf[i] = CAN.read();
        i++;
        if(i == can_dls){
          break;
        }
    }
    char buf[64];
    snprintf(buf, sizeof(buf), "CAN ID:%d DLS:%d DATA:", can_id, can_dls);
    UART.print(buf);
    for(uint8_t i = 0; i < can_dls; i++){
      UART.print("0x");
      UART.print(can_data_buf[i], HEX);
      UART.print(" ");
    }
    UART.println();
  }
  else{
    UART.println("RTR packet!");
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
  else if(strncmp(msg, "CANSEND", 7)==0){
    uint8_t d[4] = {0xff, 0x01, 0x02, 0x03};
    bool status = can_send(101, 4, d);
    snprintf(buf, sizeof(buf), "STATUS CAN SEND:%d\r\n", status);
    senddata(buf, dataSource);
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

  //CAN.setSPIFrequency(FREQUENCY);           //10E6
  CAN.setClockFrequency(CLOCKFREQUENCY);    //8E6, 16E6
  CAN.setPins(CS_CAN_PIN, CS_CAN_INT);
  CAN.begin(BITRATE);
  CAN.onReceive(onReceive);
  
  UART.println("USB init...");
}

void setup(){
  conf();     //Первичная конфигураци при старте чипа
}

void loop(){
  if(millis() - timer0 > 50){//Будем проверять не постоянно и  ждать по TIMEOUT_UART или TIMEOUT_RS485, а раз в 50мс + ожидания пакета,  должно ускорить работу.
    timer0 = millis();
    if(UART.available()){
      UART.readBytes(msgbuf, SIZEBUF);
      readdata(msgbuf, 0);  //0 значит  данные пришли с UART/USB
    }
    if(RS485.available()){
      RS485.readBytes(msgbuf, SIZEBUF);
      readdata(msgbuf, 1);  //1 значит  данные пришли с 2 SERIAL это RS485
    }
  }

  if(millis() - timer1 > 1000){
    timer1 = millis();
  }
}
