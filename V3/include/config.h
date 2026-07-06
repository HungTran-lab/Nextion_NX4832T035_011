#pragma once
#include <Arduino.h>
#include "Nextion.h"
#include "NextionObjects.h"
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Adafruit_NeoPixel.h>


/* ============ 1. ĐỊNH NGHĨA CHÂN ============ */
#define NEXTION_RX_PIN 23
#define NEXTION_TX_PIN 22

#define PIN_CB1_CONTROL 33  // Checkbox 1 (Page0) -> GPIO33
#define PIN_RD1_CONTROL 18  // Radio 1 (Page0)    -> GPIO18

#define PIN_DS18B20 5
// Đặt cùng khu vực với các #define pin khác
OneWire oneWire(PIN_DS18B20);
DallasTemperature ds18b20(&oneWire);

//=====================================================
#define WS2812_PIN   13
#define WS2812_COUNT 1

Adafruit_NeoPixel pixel(WS2812_COUNT, WS2812_PIN, NEO_GRB + NEO_KHZ800);
// Lưu trạng thái G, B hiện tại để khi chỉnh Red không làm mất 2 màu kia
uint8_t currentG = 0;
uint8_t currentB = 0;

/* ============ 2. FORWARD DECLARE CALLBACK ============
   Các hàm này được IMPLEMENT thật trong main.cpp,
   ở đây chỉ khai báo để config.h biết mà gán vào attachPop().
*/
void cb0_1_callback(void *ptr);
void cb0_2_callback(void *ptr);
void cb0_3_callback(void *ptr);
void rd0_1_callback(void *ptr);
void rd0_2_callback(void *ptr);
void rd0_3_callback(void *ptr);
void bt0_1_callback(void *ptr);
void bt0_2_callback(void *ptr);
void bt0_3_callback(void *ptr);
void sl0_1_callback(void *ptr);
void sl0_2_callback(void *ptr);

void cb1_1_callback(void *ptr);
void cb1_2_callback(void *ptr);
void cb1_3_callback(void *ptr);
void cb1_4_callback(void *ptr);


void sl0_2_callback(void *ptr) {}
void cb0_4_callback(void *ptr) {}
void cb0_5_callback(void *ptr) {}
void cb0_6_callback(void *ptr) {}

/* ============ 3. HÀM KHỞI TẠO CHÂN + UART + NEXTION ============ */
inline void nextionInit()
{
    pinMode(PIN_CB1_CONTROL, OUTPUT);
    pinMode(PIN_RD1_CONTROL, OUTPUT);
    digitalWrite(PIN_CB1_CONTROL, LOW);
    digitalWrite(PIN_RD1_CONTROL, LOW);

    nexSerial.begin(9600, SERIAL_8N1, NEXTION_RX_PIN, NEXTION_TX_PIN);
    sendCommand("bkcmd=1");
    sendCommand("page 0");
       pixel.begin();
    pixel.show(); // tắt LED lúc khởi động
}

/* ============ 4. HÀM GÁN CALLBACK CHO TỪNG OBJECT ============ */
inline void nextionAttachCallbacks()
{
    cb0_1.attachPop(cb0_1_callback, &cb0_1);
    cb0_2.attachPop(cb0_2_callback, &cb0_2);
    cb0_3.attachPop(cb0_3_callback, &cb0_3);



    bt0_1.attachPop(bt0_1_callback, &bt0_1);
    bt0_2.attachPop(bt0_2_callback, &bt0_2);
    bt0_3.attachPop(bt0_3_callback, &bt0_3);

    sl0_1.attachPop(sl0_1_callback, &sl0_1);
    
// for page 2
    cb1_1.attachPop(cb1_1_callback, &cb1_1);
    cb1_2.attachPop(cb1_2_callback, &cb1_2);
    cb1_3.attachPop(cb1_3_callback, &cb1_3);
    cb1_4.attachPop(cb1_4_callback, &cb1_4);
  

    // for page 4
    //NexWaveform s0 = NexWaveform(4, 5, "s0");
    //NexText     tx0_1 = NexText(0, 5, "t2");   // vd: hiển thị trạng thái dạng chữ

    // TODO: thêm attachPop cho object của Page 1, Page 2 khi cần
}