#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <RtcDS1302.h>
#include <ThreeWire.h>

// ── 핀 정의 ──────────────────────────────────────────────
#define TRIG_F 7
#define ECHO_F 6
#define TRIG_L 3
#define ECHO_L 2
#define TRIG_R 5
#define ECHO_R 4
#define DHT_PIN  12
#define FSR_PIN  A0
#define BUZZER   13
#define RTC_CLK  8
#define RTC_DAT  9
#define RTC_RST  10
// ─────────────────────────────────────────────────────────

#define DIST_EMPTY  24
#define DIST_FULL    5
#define FSR_THRESHOLD 300

LiquidCrystal_I2C lcd(0x27, 16, 2);
DHT dht(DHT_PIN, DHT11);
ThreeWire myWire(RTC_DAT, RTC_CLK, RTC_RST);
RtcDS1302<ThreeWire> rtc(myWire);

// LCD 커스텀 문자
byte fullBlock[8]  = {0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111,0b11111};
byte emptyBlock[8] = {0b11111,0b10001,0b10001,0b10001,0b10001,0b10001,0b10001,0b11111};

// 수신 데이터
int  countBlack  = 0;
int  countWhite  = 0;
bool hasDetergent = false;
String serialBuf = "";

// 타이머
unsigned long lastDisplay  = 0;
unsigned long lastBuzz     = 0;
unsigned long screenSwitch = 0;
unsigned long lastDHT      = 0;
unsigned long lastSonar    = 0;

bool  showScreen1 = true;
float temp = 0, hum = 0;
int   level = 0;

// ── 초음파 측정 ──
float pingCm(int trig, int echo) {
  digitalWrite(trig, LOW);  delayMicroseconds(2);
  digitalWrite(trig, HIGH); delayMicroseconds(10);
  digitalWrite(trig, LOW);
  long d = pulseIn(echo, HIGH, 15000);
  return (d == 0) ? 0 : d * 0.01715;
}

// ── 수위 계산 ──
int calcLevel(float dist) {
  if (dist <= 0 || dist > DIST_EMPTY) return 0;
  if (dist <= DIST_FULL) return 100;
  return constrain((int)((DIST_EMPTY - dist) * 100.0 / (DIST_EMPTY - DIST_FULL)), 0, 100);
}

// ── 수위 바 출력 ──
void drawBar(int lv) {
  int filled = lv * 8 / 100;
  lcd.print("[");
  for (int i = 0; i < 8; i++)
    lcd.write(i < filled ? byte(0) : byte(1));
  lcd.print("]");
}

// ── 시리얼 파싱 ──
void parseSerial() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '\n') {
      serialBuf.trim();
      int bIdx = serialBuf.indexOf('B');
      int wIdx = serialBuf.indexOf('W');
      int dIdx = serialBuf.indexOf('D');
      if (bIdx >= 0 && wIdx > bIdx && dIdx > wIdx) {
        countBlack   = serialBuf.substring(bIdx+1, wIdx).toInt();
        countWhite   = serialBuf.substring(wIdx+1, dIdx).toInt();
        hasDetergent = serialBuf.substring(dIdx+1).toInt() == 1;
      }
      serialBuf = "";
    } else if (c != '\r') {
      serialBuf += c;
    }
  }
}

void setup() {
  Serial.begin(9600);
  Wire.begin();
  lcd.init();
  lcd.createChar(0, fullBlock);
  lcd.createChar(1, emptyBlock);
  lcd.backlight();
  dht.begin();
  rtc.Begin();

  pinMode(TRIG_F, OUTPUT); pinMode(ECHO_F, INPUT);
  pinMode(TRIG_L, OUTPUT); pinMode(ECHO_L, INPUT);
  pinMode(TRIG_R, OUTPUT); pinMode(ECHO_R, INPUT);
  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);

  lcd.setCursor(0, 0); lcd.print("Laundry System");
  lcd.setCursor(0, 1); lcd.print("Initializing...");
  delay(1500);
  lcd.clear();
}

void loop() {
  unsigned long now_ms = millis();

  // ── 시리얼 수신 ──
  parseSerial();

  // ── 초음파 1초마다 ──
  if (now_ms - lastSonar >= 1000) {
    float f = pingCm(TRIG_F, ECHO_F);
    float l = pingCm(TRIG_L, ECHO_L);
    float r = pingCm(TRIG_R, ECHO_R);
    float avg = 0; int cnt = 0;
    if (f > 0) { avg += f; cnt++; }
    if (l > 0) { avg += l; cnt++; }
    if (r > 0) { avg += r; cnt++; }
    if (cnt > 0) avg /= cnt;
    level = calcLevel(avg);
    lastSonar = now_ms;
  }

  // ── DHT 2초마다 ──
  if (now_ms - lastDHT >= 2000) {
    float t = dht.readTemperature();
    float hu = dht.readHumidity();
    if (!isnan(t))  temp = t;
    if (!isnan(hu)) hum  = hu;
    lastDHT = now_ms;
  }

  // ── FSR ──
  bool hasCloth = (analogRead(FSR_PIN) > FSR_THRESHOLD);

  // ── RTC ──
  RtcDateTime dt = rtc.GetDateTime();
  int h = dt.Hour(), m = dt.Minute(), s = dt.Second();

  // ── 화면 전환 10초마다 ──
  if (now_ms - screenSwitch >= 10000) {
    screenSwitch = now_ms;
    showScreen1 = !showScreen1;
    lcd.clear();
  }

  // ── LCD 출력 1초마다 ──
  if (now_ms - lastDisplay >= 1000) {
    lastDisplay = now_ms;
    char buf[17];

    if (showScreen1) {
      lcd.setCursor(0, 0);
      snprintf(buf, sizeof(buf), "%02d:%02d:%02d", h, m, s);
      lcd.print(buf);
      lcd.setCursor(0, 1);
      snprintf(buf, sizeof(buf), "T:%dC  H:%d%%", (int)temp, (int)hum);
      lcd.print(buf);
    } else {
      lcd.setCursor(0, 0);
      drawBar(level);
      snprintf(buf, sizeof(buf), "%3d%%", level);
      lcd.print(buf);
      lcd.setCursor(0, 1);
      snprintf(buf, sizeof(buf), "B:%d W:%d Soap:%s",
               countBlack, countWhite, hasDetergent ? "T" : "F");
      lcd.print(buf);
    }
  }

  // ── 부저: 세탁물 감지 ──
  static bool prevCloth = false;
  if (hasCloth && !prevCloth) tone(BUZZER, 1000, 200);
  prevCloth = hasCloth;

  // ── 부저: 수위 90% 이상 ──
  if (level >= 90 && millis() - lastBuzz >= 2000) {
    tone(BUZZER, 2000, 150); lastBuzz = millis();
  }

  // ── 부저: 습도 80% 이상 ──
  if (hum >= 80.0 && millis() - lastBuzz >= 3000) {
    tone(BUZZER, 1500, 100); lastBuzz = millis();
  }
}
