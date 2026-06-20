# 세탁물 감지 자동화 시스템

## 프로젝트 개요
- **학교**: 광운대학교 정보융합학부
- **과목**: 창의설계입문
- **팀명**: 최치민과 아이들
- **팀원**: 조예은(조장), 최치민, 이선우, 오수아
- **플랫폼**: Arduino Uno + Python (노트북)

---

## 시스템 구조

```
[안드로이드 폰 카메라] → (IP Webcam 무선)
        ↓
[노트북 Python (Jupyter)]
  - YOLOv8 캡슐세제 인식
  - 색상 분류 (BLACK / WHITE)
  - ipywidgets GUI
        ↓ (시리얼 통신 B{n}W{n}D{0/1})
[Arduino Uno]
  - LCD 1602A I2C 출력
  - 초음파 센서 3개 (수위 측정)
  - DHT11 (온습도)
  - DS1302 RTC (시계)
  - FSR 압력센서 (세탁물 감지)
  - 부저 (경고음)
```

---

## 핀맵

| 부품 | 핀 |
|---|---|
| HC-SR04 Front | TRIG D7 / ECHO D6 |
| HC-SR04 Left | TRIG D3 / ECHO D2 |
| HC-SR04 Right | TRIG D5 / ECHO D4 |
| DHT11 | D12 |
| FSR 압력 센서 | A0 |
| DS1302 RTC | CLK D8 / DAT D9 / RST D10 |
| LCD I2C | SDA A4 / SCL A5 |
| 부저 | D13 |

---

## Arduino 라이브러리

| 라이브러리 | 용도 |
|---|---|
| LiquidCrystal I2C | LCD 출력 |
| DHT sensor library | 온습도 센서 |
| Rtc by Makuna | DS1302 RTC |
| Adafruit Unified Sensor | DHT 의존성 |

---

## Python 패키지

```
pip install opencv-python==4.8.1.78
pip install ultralytics
pip install pyserial
pip install ipywidgets
pip install "numpy<2"
```

---

## LCD 화면 구성

**화면 1** (10초마다 전환)
```
12:34:56
T:25C  H:60%
```

**화면 2**
```
[■■■■□□□□] 50%
B:2 W:3 Soap:F
```

---

## Python GUI (laundry.ipynb)

| 요소 | 기능 |
|---|---|
| Connect & Start | IP 입력 후 카메라 + Arduino 연결 |
| R Reset | B/W 카운트 및 Soap 초기화 |
| Q Quit | 종료 |
| IP 입력란 | IP Webcam 주소 입력 |
| 카메라 화면 | 실시간 인식 결과 표시 |
| B/W/Soap 표시 | 세탁물 현황 |

---

## 인식 로직

### 색상 분류 (HSV 기반)
| ID | 종류 | 조건 |
|---|---|---|
| WHITE | 흰색 | 채도<50, 명도>180 |
| BLACK | 어두운색 | 명도<70 |

### 캡슐세제 인식
- YOLOv8n 모델 (`best.pt`)
- Roboflow로 라벨링 (135장 → augmentation 405장)
- Google Colab T4 GPU로 학습 (50 epochs)
- mAP50: **99.4%**, mAP50-95: **97.8%**
- 캡슐세제 감지 시 Soap 토글 (T↔F)

---

## 수위 측정 방식
- 초음파 센서 3개 평균값 사용
- 45도 각도로 바구니 내부 측정
- 바구니 높이: 30cm
- 기준값: DIST_EMPTY=24cm, DIST_FULL=5cm
- 수위 90% 이상 시 부저 경고

---

## 부저 조건
| 조건 | 동작 |
|---|---|
| 세탁물 새로 올려놓을 때 | 짧은 삐 (1회) |
| 수위 90% 이상 | 2초마다 경고음 |
| 습도 80% 이상 | 3초마다 경고음 |

---

## 파일 구조

```
창설입/
├── laundry_main/
│   └── laundry_main.ino   # Arduino 통합 코드
├── laundry.ipynb          # Python GUI + 카메라 인식
├── color_detect.py        # 이전 버전 (단독 실행용)
├── best.pt                # YOLOv8 학습된 모델
├── learnig_photos/        # 캡슐세제 학습 사진 (135장)
└── README.md
```

---

## 진행 이력

| 날짜 | 내용 |
|---|---|
| 초기 | HuskyLens 2 I2C/Serial 연결 실패 |
| - | IP Webcam (Android) 무선 스트림으로 대체 |
| - | OpenCV 카메라 인식 문제 → Jupyter ipywidgets로 해결 |
| - | YOLOv8 캡슐세제 모델 학습 완료 (mAP 99.4%) |
| - | Arduino DHT11 핀 A1→D12 변경으로 온습도 정상 동작 |
| - | NewPing 라이브러리 tone() 충돌 → 직접 구현으로 교체 |
| - | LCD 커스텀 문자(■/□) 수위 바 구현 |
