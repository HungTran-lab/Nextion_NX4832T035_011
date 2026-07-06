#include <Arduino.h>
#include "config.h"

// ---- Forward declaration callback (bắt buộc với PlatformIO .cpp) ----
void cb0_1_callback(void *ptr);
void cb0_2_callback(void *ptr);
void cb0_3_callback(void *ptr);
//void cb0_4_callback(void *ptr); // placeholder - chưa dùng
//void cb0_5_callback(void *ptr); // placeholder - chưa dùng
//void cb0_6_callback(void *ptr); // placeholder - chưa dùng
void bt0_1_callback(void *ptr);
void bt0_2_callback(void *ptr);
void bt0_3_callback(void *ptr);
void sl0_1_callback(void *ptr);
//void sl0_2_callback(void *ptr); // placeholder - chưa dùng

void cb1_1_callback(void *ptr);
void cb1_2_callback(void *ptr);
void cb1_3_callback(void *ptr);
void cb1_4_callback(void *ptr);

void updateStatusText(const char *msg);
uint8_t tempToWaveByte(float tempC);

void setup()
{
    Serial.begin(115200); // Debug qua USB (UART0)

    nextionInit();             // pinMode + nexSerial.begin + sendCommand + ds18b20.begin()
    nextionAttachCallbacks();  // gán attachPop cho toàn bộ object

    Serial.println("ESP32 san sang.");
}

void loop()
{
    // Bắt buộc gọi liên tục để thư viện đọc UART và tự gọi callback tương ứng
    nexLoop(nex_listen_list);

    // Đọc và gửi nhiệt độ DS18B20 mỗi 2 giây
    static unsigned long lastTempRead = 0;
    if (millis() - lastTempRead >= 2000)
    {
        lastTempRead = millis();

        ds18b20.requestTemperatures();
        float tempC = ds18b20.getTempCByIndex(0);

        if (tempC != DEVICE_DISCONNECTED_C)
        {
            nb0_1.setValue((int32_t)tempC); // Number Page0 - hiển thị số nguyên

            char tempBuf[16];
            snprintf(tempBuf, sizeof(tempBuf), "%.1f", tempC); // "32.5"
            tx0_1.setText(tempBuf); // Text Page0 - hiển thị số thập phân

            // ---- Page 4: Text + Waveform ----
            tx4_1.setText(tempBuf);
            uint8_t waveVal = tempToWaveByte(tempC);
            s0.addValue(0, waveVal); // đẩy điểm vào đồ thị, kênh 0

            Serial.print("Nhiet do: ");
            Serial.println(tempC);
        }
        else
        {
            Serial.println("Loi: khong doc duoc DS18B20");
        }
    }
}

/* ================== HÀM QUY ĐỔI NHIỆT ĐỘ -> WAVEFORM (0-255) ================== */
uint8_t tempToWaveByte(float tempC)
{
    float clamped = constrain(tempC, 25.0, 35.0); // khoảng quan tâm 0-50°C
    return (uint8_t)map((long)(clamped * 10), 0, 500, 0, 255);
}

/* ================== CALLBACK CHO CHECKBOX PAGE 0 ================== */
void cb0_1_callback(void *ptr)
{
    uint32_t value = 0;
    cb0_1.getValue(&value);
    Serial.print("Checkbox 1 (Page0) = ");
    Serial.println(value);
    digitalWrite(PIN_CB1_CONTROL, value ? HIGH : LOW); // GPIO33
}

void cb0_2_callback(void *ptr)
{
    uint32_t value = 0;
    cb0_2.getValue(&value);
    Serial.print("Checkbox 2 (Page0) = ");
    Serial.println(value);
    digitalWrite(PIN_RD1_CONTROL, value ? HIGH : LOW); // GPIO18
}

void cb0_3_callback(void *ptr)
{
    uint32_t value = 0;
    cb0_3.getValue(&value);
    Serial.print("Checkbox 3 (Page0) = ");
    Serial.println(value);
}

// ---- Placeholder, chưa gán chức năng thật ----


/* ================== CALLBACK CHO BUTTON PAGE 0 ================== */
void bt0_1_callback(void *ptr)
{
    Serial.println("Button ActionX (Page0) duoc nhan");
}

void bt0_2_callback(void *ptr)
{
    Serial.println("Button ActionY (Page0) duoc nhan");
}

void bt0_3_callback(void *ptr)
{
    Serial.println("Button ActionZ (Page0) duoc nhan");
}

/* ================== CALLBACK CHO SLIDER PAGE 0 ================== */
void sl0_1_callback(void *ptr)
{
    uint32_t value = 0;
    sl0_1.getValue(&value); // 0-255 nếu range slider đã set đúng

    Serial.print("Slider Red (h0) = ");
    Serial.println(value);

    pixel.setPixelColor(0, pixel.Color((uint8_t)value, currentG, currentB));
    pixel.show();
}



/* ================== CALLBACK CHO CHECKBOX PAGE 1 ================== */
void cb1_1_callback(void *ptr)
{
    uint32_t value = 0;
    cb1_1.getValue(&value);
    Serial.print("Checkbox 1 (Page1) = ");
    Serial.println(value);
    digitalWrite(PIN_CB1_CONTROL, value ? HIGH : LOW); // GPIO33, chung với cb0_1
}

void cb1_2_callback(void *ptr)
{
    uint32_t value = 0;
    cb1_2.getValue(&value);
    Serial.print("Checkbox 2 (Page1) = ");
    Serial.println(value);
}

void cb1_3_callback(void *ptr)
{
    uint32_t value = 0;
    cb1_3.getValue(&value);
    Serial.print("Checkbox 3 (Page1) = ");
    Serial.println(value);
}

void cb1_4_callback(void *ptr)
{
    uint32_t value = 0;
    cb1_4.getValue(&value);
    Serial.print("Checkbox 4 (Page1) = ");
    Serial.println(value);
}

/* ================== HÀM PHỤ ================== */
void updateStatusText(const char *msg)
{
    tx0_1.setText(msg);
    //tx4_1.setText(msg);
}