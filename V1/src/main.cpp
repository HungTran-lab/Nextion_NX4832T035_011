/*
  ===================================================================
  TEST NEXTION NX4832T035 VOI ESP32 - Khong dung thu vien Nextion
  ===================================================================
  Giao tiep truc tiep qua UART bang giao thuc Instruction Set cua Nextion.
  Ly do khong dung thu vien ITEADLIB: thu vien mac dinh dung Serial2
  voi chan RX=16/TX=17, kho custom sang chan 22/23 ma khong sua source
  thu vien. Viet raw serial de kiem soat toan bo va de debug.

  ---------------- YEU CAU CAU HINH TREN NEXTION EDITOR -------------
  1) Page 0 phai co cac component dung ID sau (kiem tra trong panel
     thuoc tinh cua tung component, muc "id"):
        t2  (Text)     -> id = 5
        h0  (Slider)   -> id = 7
        c0  (Checkbox) -> id = 8
        r0  (Radio)    -> id = 9
  2) Voi c0 va r0: vao thuoc tinh component, tick chon
     "Send Component ID" trong muc Touch Release Event.
     (Neu khong tick, Nextion se KHONG gui event ve ESP32 khi nhan)
  3) Baudrate Nextion phai la 9600 (mac dinh). Neu ban da doi baudrate
     trong Nextion Editor (lenh "baud=..."), sua lai NEXTION_BAUD ben duoi.
  4) LUU Y VE RADIO r0: component Radio trong Nextion hoat dong theo
     kieu "single-select trong 1 nhom". Neu chi co 1 radio duy nhat,
     khi nhan no se chuyen val ve 1 va KHONG tu chuyen ve lai 0 khi
     nhan lan nua (radio khong toggle nhu checkbox). Neu muon on/off
     that su bang 1 nut, nen dung Checkbox. Code ben duoi van doc
     r0.val binh thuong (0/1) theo yeu cau giu nguyen r0 cua ban,
     nhung ban se thay buzzer chi tat duoc neu co thao tac khac lam
     r0.val tro ve 0 (vi du dung 2 radio cung group, hoac dung lenh
     ESP32 gui nguoc lai "r0.val=0").

  5) DA CHUYEN DOC DS18B20 SANG NON-BLOCKING (setWaitForConversion(false) +
     state machine trong loop()). sensors.requestTemperatures() chi gui
     lenh bat dau do, ESP32 tiep tuc chay cac viec khac (poll slider,
     lang nghe Nextion) trong luc cho ~750ms de sensor do xong, thay vi
     dung im nhu truoc.

  ---------------------- SO DO CHAN --------------------------------
    FET_PIN      33   -> Nextion c0 (checkbox) dieu khien
    BUZZER_PIN   18   -> Nextion r0 (radio) dieu khien
    WS2812_PIN   13   -> Nextion h0 (slider) dieu khien do sang, mau do
    DS18B20_PIN  5    -> Nextion t2 (text) hien thi nhiet do
    Nextion TX -> ESP32 GPIO22 (RX2)
    Nextion RX -> ESP32 GPIO23 (TX2)
    Nextion VCC -> nguon 5V rieng (khong lay tu chan 3V3/5V yeu cua ESP32)
    Nextion GND -> GND chung voi ESP32
  ===================================================================
*/

#include <OneWire.h>
#include <DallasTemperature.h>
#include <Adafruit_NeoPixel.h>

// ---------------- Dinh nghia chan ----------------
#define FET_PIN      33
#define BUZZER_PIN   18
#define WS2812_PIN   13
#define WS2812_COUNT 1
#define DS18B20_PIN  5

#define NEXTION_RX_PIN 23   // ESP32 nhan tu Nextion TX
#define NEXTION_TX_PIN 22   // ESP32 gui toi Nextion RX
#define NEXTION_BAUD   9600

// ---------------- ID component (theo Nextion Editor) ----------------
#define CID_T2 5
#define CID_H0 7
#define CID_C0 8
#define CID_R0 9

// ---------------- Doi tuong phan cung ----------------
OneWire oneWire(DS18B20_PIN);
DallasTemperature sensors(&oneWire);
Adafruit_NeoPixel pixels(WS2812_COUNT, WS2812_PIN, NEO_GRB + NEO_KHZ800);

// ---------------- Bien trang thai ----------------
bool fetState    = false;   // trang thai FET (theo c0.val)
bool buzzerState = false;   // trang thai buzzer (theo r0.val)
uint8_t sliderPercent = 0;  // gia tri slider h0 (0-100)

unsigned long lastTempRead   = 0;
const unsigned long TEMP_INTERVAL = 2000;   // khoang cach giua 2 lan BAT DAU do (khong tinh thoi gian cho conversion)

// ---- State machine cho DS18B20 non-blocking ----
enum TempState { TEMP_IDLE, TEMP_WAITING_CONVERSION };
TempState tempState = TEMP_IDLE;
unsigned long tempConversionStart = 0;
unsigned long tempConversionDelay = 750; // se tinh lai chinh xac trong setup() theo do phan giai

unsigned long lastSliderPoll = 0;
const unsigned long SLIDER_POLL_INTERVAL = 200; // hoi gia tri slider moi 200ms

// pendingQuery: dung de biet phan hoi 0x71 (get value) dang tra loi cho component nao
enum PendingQuery { QUERY_NONE, QUERY_C0, QUERY_R0, QUERY_H0 };
PendingQuery pendingQuery = QUERY_NONE;

// ==================================================================
//                      HAM GUI LENH TOI NEXTION
// ==================================================================
void nextionSendCommand(const String &cmd) {
  Serial2.print(cmd);
  Serial2.write(0xFF);
  Serial2.write(0xFF);
  Serial2.write(0xFF);
}

// Cap nhat text hien thi nhiet do len t2
void updateTempDisplay(float tempC) {
  String txt;
  if (tempC == DEVICE_DISCONNECTED_C) {
    txt = "ERR";
  } else {
    txt = String(tempC, 1) + " C";
  }
  String cmd = "t2.txt=\"" + txt + "\"";
  nextionSendCommand(cmd);
}

// Gui lenh "get xxx.val" va danh dau dang cho phan hoi cua component nao
void requestComponentValue(const char* compName, PendingQuery q) {
  pendingQuery = q;
  String cmd = "get ";
  cmd += compName;
  cmd += ".val";
  nextionSendCommand(cmd);
}

// ==================================================================
//                XU LY 1 FRAME DU LIEU NHAN TU NEXTION
// ==================================================================
// frame[] la du lieu da bo phan duoi 0xFF 0xFF 0xFF
// len la so byte hop le trong frame
void processNextionFrame(uint8_t *frame, uint8_t len) {
  if (len == 0) return;

  uint8_t cmdByte = frame[0];

  // 0x65: Touch event (page_id, component_id, event_type)
  if (cmdByte == 0x65 && len >= 4) {
    uint8_t pageId = frame[1];
    uint8_t compId = frame[2];
    uint8_t eventType = frame[3]; // 0x01 = press, 0x00 = release

    Serial.printf("[Nextion] Touch event: page=%d comp=%d type=%d\n",
                  pageId, compId, eventType);

    if (compId == CID_C0) {
      requestComponentValue("c0", QUERY_C0);
    } else if (compId == CID_R0) {
      requestComponentValue("r0", QUERY_R0);
    }
  }
  // 0x71: Numeric data return tu lenh "get"
  else if (cmdByte == 0x71 && len >= 5) {
    uint32_t value = (uint32_t)frame[1] |
                      ((uint32_t)frame[2] << 8) |
                      ((uint32_t)frame[3] << 16) |
                      ((uint32_t)frame[4] << 24);

    switch (pendingQuery) {
      case QUERY_C0:
        fetState = (value != 0);
        digitalWrite(FET_PIN, fetState ? HIGH : LOW);
        Serial.printf("[Nextion] c0.val = %lu -> FET %s\n",
                      (unsigned long)value, fetState ? "ON" : "OFF");
        break;

      case QUERY_R0:
        buzzerState = (value != 0);
        digitalWrite(BUZZER_PIN, buzzerState ? HIGH : LOW);
        Serial.printf("[Nextion] r0.val = %lu -> Buzzer %s\n",
                      (unsigned long)value, buzzerState ? "ON" : "OFF");
        break;

      case QUERY_H0:
        sliderPercent = (uint8_t)constrain(value, 0, 100);
        {
          uint8_t brightness = map(sliderPercent, 0, 100, 0, 255);
          pixels.setPixelColor(0, pixels.Color(brightness, 0, 0)); // mau do
          pixels.show();
        }
        Serial.printf("[Nextion] h0.val = %lu%% -> WS2812 red brightness=%d\n",
                      (unsigned long)value,
                      map(sliderPercent, 0, 100, 0, 255));
        break;

      default:
        break;
    }
    pendingQuery = QUERY_NONE;
  }
  else {
    Serial.printf("[Nextion] Frame khong xu ly, cmdByte=0x%02X len=%d\n",
                  cmdByte, len);
  }
}

// ==================================================================
//         DOC DU LIEU TU SERIAL2 (NON-BLOCKING) VA TACH FRAME
// ==================================================================
void checkNextionEvents() {
  static uint8_t buf[32];
  static uint8_t idx = 0;

  while (Serial2.available()) {
    uint8_t b = Serial2.read();

    if (idx < sizeof(buf)) {
      buf[idx++] = b;
    } else {
      // tran buffer -> reset de tranh loi
      idx = 0;
      continue;
    }

    // Kiem tra 3 byte 0xFF lien tiep o cuoi buffer -> ket thuc 1 frame
    if (idx >= 3 &&
        buf[idx - 1] == 0xFF &&
        buf[idx - 2] == 0xFF &&
        buf[idx - 3] == 0xFF) {
      uint8_t frameLen = idx - 3;
      processNextionFrame(buf, frameLen);
      idx = 0;
    }
  }
}

// ==================================================================
//                              SETUP
// ==================================================================
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("=== Bat dau test Nextion NX4832T035 voi ESP32 ===");

  // UART toi Nextion
  Serial2.begin(NEXTION_BAUD, SERIAL_8N1, NEXTION_RX_PIN, NEXTION_TX_PIN);

  // Cac chan dieu khien
  pinMode(FET_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(FET_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  // DS18B20 - cau hinh che do NON-BLOCKING
  sensors.begin();
  sensors.setWaitForConversion(false);  // khong cho sensors.requestTemperatures() tu block CPU
  sensors.setResolution(12);            // 12-bit (mac dinh), do phan giai cao nhat nhung cho lau nhat (~750ms)
  tempConversionDelay = sensors.millisToWaitForConversion(sensors.getResolution());
  Serial.printf("[DS18B20] Thoi gian cho conversion (khong block): %lu ms\n", tempConversionDelay);

  // WS2812
  pixels.begin();
  pixels.setBrightness(255);
  pixels.setPixelColor(0, pixels.Color(0, 0, 0));
  pixels.show();

  // Reset ve trang gio khoi dong sach (tuy chon)
  delay(300);
  nextionSendCommand("page 0");

  // Hien thi gia tri khoi tao tren t2
  nextionSendCommand("t2.txt=\"--.- C\"");

  Serial.println("Setup xong. Dang lang nghe su kien tu Nextion...");
}

// ==================================================================
//                               LOOP
// ==================================================================
void loop() {
  // 1) Luon lang nghe du lieu tu Nextion (khong chan chuong trinh)
  checkNextionEvents();

  // 2) Doc nhiet do DS18B20 theo kieu NON-BLOCKING (state machine 2 buoc)
  unsigned long now = millis();

  if (tempState == TEMP_IDLE) {
    if (now - lastTempRead >= TEMP_INTERVAL) {
      sensors.requestTemperatures();   // chi GUI LENH bat dau do, khong cho (vi da set false)
      tempConversionStart = now;
      tempState = TEMP_WAITING_CONVERSION;
    }
  }
  else if (tempState == TEMP_WAITING_CONVERSION) {
    if (now - tempConversionStart >= tempConversionDelay) {
      float tempC = sensors.getTempCByIndex(0);   // lay ket qua, khong con blocking
      Serial.printf("[DS18B20] Nhiet do = %.1f C\n", tempC);
      updateTempDisplay(tempC);

      lastTempRead = now;
      tempState = TEMP_IDLE;
    }
  }

  // 3) Hoi gia tri slider h0 dinh ky (slider thuong khong tu gui event
  //    lien tuc khi keo, nen phai chu dong poll)
  if (now - lastSliderPoll >= SLIDER_POLL_INTERVAL) {
    lastSliderPoll = now;
    if (pendingQuery == QUERY_NONE) {
      requestComponentValue("h0", QUERY_H0);
    }
  }
}