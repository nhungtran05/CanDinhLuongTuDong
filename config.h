#pragma once
#include <Arduino.h>

// ============================================================================
// 1. PHAN BO CHAN VI DIEU KHIEN ARDUINO UNO R3 (BANG 3.2)
// ============================================================================
constexpr uint8_t PIN_HX711_DT   = 2;   // Du lieu noi tiep HX711
constexpr uint8_t PIN_HX711_SCK  = 3;   // Xung nhip HX711
constexpr uint8_t PIN_SENSOR_BOX = 4;   // Cam bien hong ngoai E3F-DS30C4 (NPN)

constexpr uint8_t PIN_BTS_RPWM   = 5;   // BTS7960 - Xung PWM chieu thuan
constexpr uint8_t PIN_BTS_LPWM   = 6;   // BTS7960 - Xung PWM chieu nghich
constexpr uint8_t PIN_BTS_EN     = 7;   // BTS7960 - R_EN va L_EN noi chung

constexpr uint8_t PIN_SERVO_GATE = 9;   // Tin hieu PWM dieu khien Servo MG996R
constexpr uint8_t PIN_LED_ERR    = 13;  // LED / Coi bao trang thai loi

// Ma tran phim 4x4
constexpr uint8_t KP_ROWS = 4;
constexpr uint8_t KP_COLS = 4;
const uint8_t KP_ROW_PINS[KP_ROWS] = {8, 10, 11, 12};
const uint8_t KP_COL_PINS[KP_COLS] = {A0, A1, A2, A3};

// Man hinh LCD 16x2 giao tiep I2C (SDA = A4, SCL = A5)
constexpr uint8_t LCD_I2C_ADDR = 0x27;  // Doi thanh 0x3F neu module dung dia chi 0x3F
constexpr uint8_t LCD_COLS     = 16;
constexpr uint8_t LCD_ROWS     = 2;

// ============================================================================
// 2. THAM SO CO KHI & CHAP HANH (CAN CAN CHINH THEO MO HINH THUC TE)
// ============================================================================
constexpr int     SERVO_ANG_CLOSE = 0;    // Goc dong kin cua xa (do)
constexpr int     SERVO_ANG_SLOW  = 20;   // Goc mo hep xa cham Qc ~ 4 g/s (do)
constexpr int     SERVO_ANG_FAST  = 60;   // Goc mo rong xa nhanh Qn ~ 22 g/s (do)

constexpr uint8_t BELT_PWM_RUN    = 200;  // Toc do bang tai chay binh thuong (0-255)
constexpr uint8_t BELT_PWM_JAM    = 160;  // Toc do dao chieu xu ly ket hop (0-255)

// ============================================================================
// 3. THAM SO DO LUONG & BO LOC SO (MUC 2.5, 3.3, 4.2)
// ============================================================================
constexpr uint8_t FILTER_WIN_MAX     = 24;    // Kich thuoc bo dem toi da
constexpr uint8_t FILTER_WIN_FILL    = 6;     // So mau loc khi dang xa (do tre thap)
constexpr uint8_t FILTER_WIN_STATIC  = 24;    // So mau loc khi can bi / kiem tra cuoi
constexpr float   STABLE_EPSILON_G   = 0.20f; // Nguong dao dong toi da de coi la on dinh (g)
constexpr float   LOADCELL_MAX_G     = 900.0f;// Nguong bao ve qua tai cho loadcell 1 kg (g)

// ============================================================================
// 4. THAM SO THUAT TOAN DINH LUONG & THOI GIAN (BANG 1.3, MUC 4.4 - 4.7)
// ============================================================================
constexpr float   MASS_MIN_G         = 20.0f; // Khoi luong dat toi thieu (g)
constexpr float   MASS_MAX_G         = 500.0f;// Khoi luong dat toi da (g)
constexpr float   DEFAULT_TARGET_G   = 100.0f;// Khoi luong dat mac dinh ban dau (g)

constexpr float   SLOW_WINDOW_DELTA  = 15.0f; // Cua so xa cham Delta (g)
constexpr float   DEFAULT_DROP_K     = 1.4f;  // Luong bu dong roi khoi tao K0 (g)
constexpr float   LEARN_ALPHA        = 0.5f;  // He so hoc alpha cap nhat K (0 < alpha <= 1)
constexpr float   DROP_K_MAX         = 15.0f; // Gioi han tren cua he so bu K (g)
constexpr float   MASS_TOLERANCE_G   = 0.5f;  // Dung sai cho phep tai 100 g (+/- 0.5 g)
constexpr uint8_t MAX_TOPUP_COUNT    = 3;     // So lan bo sung xung vi luong toi da

// Rang buoc khoi luong bi hop rong hop le (g)
constexpr float   TARE_MIN_G         = 10.0f; // Nho hon nguong nay coi nhu khong co hop
constexpr float   TARE_MAX_G         = 250.0f;// Lon hon nguong nay coi nhu co vat la/qua tai

// Cac moc thoi gian dieu khien (ms)
constexpr unsigned long T_SENSOR_DEBOUNCE = 40;    // Chong nhieu cam bien E3F-DS30C4
constexpr unsigned long T_STOP_SETTLE     = 500;   // Cho tat dao dong sau khi dung bang tai
constexpr unsigned long T_VALVE_SETTLE    = 600;   // Cho dong roi het & on dinh sau dong van
constexpr unsigned long T_TOPUP_PULSE     = 140;   // Thoi gian mo van bo sung xung nho
constexpr unsigned long T_BOX_RELEASE     = 2500;  // Thoi gian chay bang tai day hop thanh pham
constexpr unsigned long T_FILL_TIMEOUT    = 20000; // Qua thoi gian xa toi da (bao het lieu/ket)
constexpr unsigned long T_LCD_REFRESH     = 200;   // Chu ky lam tuoi LCD (5 Hz)

// ============================================================================
// 5. MA TRANG THAI FSM VA MA LOI HE THONG
// ============================================================================
enum SystemState : uint8_t {
  S_IDLE = 0,   // Cho lenh khoi dong
  S_RUN,        // Bang tai chay dua hop vao vi tri can
  S_STOP,       // Dung bang tai, cho het rung co khi
  S_TARE,       // Can bi hop rong
  S_FAST,       // Xa nhanh (mo rong van)
  S_SLOW,       // Xa cham (mo hep van)
  S_SETTLE,     // Dong van, cho vat lieu roi het & on dinh
  S_CHECK,      // Kiem tra khoi luong cuoi, cap nhat K
  S_TOPUP,      // Bo sung xung vi luong (khong chan millis)
  S_RELEASE,    // Day hop thanh pham ra khoi be can
  S_ERROR       // Trang thai loi an toan
};

enum ErrorCode : uint8_t {
  ERR_NONE = 0,
  ERR_FILL_TIMEOUT, // E01: Qua thoi gian xa (het vat lieu hoac ket pheu)
  ERR_BOX_LOST,     // E02: Mat tin hieu hop trong luc dang xa lieu
  ERR_INVALID_TARE, // E03: Khoi luong bi khong hop le (khong co hop / vat la)
  ERR_OVERLOAD,     // E04: Qua tai loadcell (> 900 g)
  ERR_ESTOP         // E05: Dung khan cap boi nguoi van hanh (phim #)
};
