#include <FastLED.h>
#include <Wire.h>

#define I2C_ADDR 10

// --- CẤU HÌNH LED ---
#define FW_TAIL_LEN  8
#define FW_BOOM_LEN  4
#define FW_TOTAL_LEN (FW_TAIL_LEN + FW_BOOM_LEN) // 12 led
#define RIVER_LEN    18
#define FENCE_LEN    6

// Tổng số LED để cấp phát bộ nhớ (Mỗi dải 1 pin riêng nên khai báo mảng riêng hoặc mảng tổng)
// Ở đây dùng mảng riêng cho dễ quản lý
CRGB ledsFW1[FW_TOTAL_LEN];
CRGB ledsFW2[FW_TOTAL_LEN];
CRGB ledsRiver[RIVER_LEN];
CRGB ledsFence1[FENCE_LEN];
CRGB ledsFence2[FENCE_LEN];

// GPIO
#define PIN_FW1    5
#define PIN_FW2    18
#define PIN_RIVER  32
#define PIN_FENCE1 33
#define PIN_FENCE2 25

volatile uint8_t cmd = 0;
uint8_t lastCmd = 0;
unsigned long timer = 0; // Timer chung cho các hiệu ứng

// Trạng thái Pháo hoa
enum FWState { FW_IDLE, FW_SHOOTING, FW_EXPLODING, FW_HOLDING, FW_FADING };
FWState fwState = FW_IDLE;
unsigned long fwTimer = 0;
int fwStep = 0;
bool fwShort = false; // Cờ cho pháo nổ ngắn

void receiveEvent(int howMany) { 
if (Wire.available()) cmd = Wire.read(); 
}

void setup() {
FastLED.addLeds<WS2812B, PIN_FW1, GRB>(ledsFW1, FW_TOTAL_LEN);
FastLED.addLeds<WS2812B, PIN_FW2, GRB>(ledsFW2, FW_TOTAL_LEN);
FastLED.addLeds<WS2812B, PIN_RIVER, GRB>(ledsRiver, RIVER_LEN);
FastLED.addLeds<WS2812B, PIN_FENCE1, GRB>(ledsFence1, FENCE_LEN);
FastLED.addLeds<WS2812B, PIN_FENCE2, GRB>(ledsFence2, FENCE_LEN);

FastLED.setBrightness(150);
Wire.begin(I2C_ADDR);
Wire.onReceive(receiveEvent);
}

// --- CÁC HÀM XỬ LÝ PHÁO HOA ---
void triggerFirework(bool isShort) {
fwState = FW_SHOOTING;
fwTimer = millis();
fwStep = 0;
fwShort = isShort;
// Xóa sạch cũ
fill_solid(ledsFW1, FW_TOTAL_LEN, CRGB::Black);
fill_solid(ledsFW2, FW_TOTAL_LEN, CRGB::Black);
}

void updateFireworks() {
if (fwState == FW_IDLE) return;

unsigned long now = millis();

// 1. Giai đoạn Bắn lên (Shooting)
if (fwState == FW_SHOOTING) {
if (now - fwTimer > 50) { // Tốc độ bắn
    fwTimer = now;
    fill_solid(ledsFW1, FW_TAIL_LEN, CRGB::Black);
    fill_solid(ledsFW2, FW_TAIL_LEN, CRGB::Black);
    
    // Tạo đạn chạy
    if (fwStep < FW_TAIL_LEN) {
    ledsFW1[fwStep] = CRGB::Gold;
    ledsFW2[fwStep] = CRGB::Gold;
    // Tạo đuôi mờ
    if(fwStep > 0) { ledsFW1[fwStep-1] = CRGB(100,50,0); ledsFW2[fwStep-1] = CRGB(100,50,0); }
    fwStep++;
    } else {
    fwState = FW_EXPLODING;
    fwStep = 0;
    }
}
}
// 2. Giai đoạn Nổ (Exploding)
else if (fwState == FW_EXPLODING) {
// Hiệu ứng nổ bung
CRGB color = CRGB::Gold;
if (cmd == 18 || cmd == 39) color = CRGB::Blue; // Lệnh nở hoa màu sắc?????????????????????????

// Nếu là short (rap cuối) thì chỉ sáng 2 led đầu
int boomSize = fwShort ? 2 : FW_BOOM_LEN;

fill_solid(ledsFW1 + FW_TAIL_LEN, boomSize, color);
fill_solid(ledsFW2 + FW_TAIL_LEN, boomSize, color);

// Logic chuyển trạng thái
if (cmd == 18 || cmd == 27) { // Các lệnh yêu cầu giữ (Hold)
    fwState = FW_HOLDING;
    fwTimer = now; 
} else {
    fwState = FW_FADING; // Nổ xong tắt dần ngay
}
}
// 3. Giai đoạn Giữ (Holding) - Cho các lệnh đặc biệt
else if (fwState == FW_HOLDING) {
    // Rung rinh nhẹ độ sáng tạo cảm giác cháy
    if (random8() < 50) {
    int idx = FW_TAIL_LEN + random8(FW_BOOM_LEN);
    ledsFW1[idx] += CRGB(20,20,20);
    ledsFW2[idx] += CRGB(20,20,20);
    }
    // Master sẽ gửi lệnh tắt hoặc lệnh khác để thoát trạng thái này
}
// 4. Giai đoạn Tàn (Fading)
else if (fwState == FW_FADING) {
fadeToBlackBy(ledsFW1 + FW_TAIL_LEN, FW_BOOM_LEN, 20);
fadeToBlackBy(ledsFW2 + FW_TAIL_LEN, FW_BOOM_LEN, 20);
// Kiểm tra xem đã tắt hẳn chưa
if (ledsFW1[FW_TAIL_LEN].getAverageLight() == 0) fwState = FW_IDLE;
}
}

// --- CÁC HÀM XỬ LÝ SÔNG & RÀO ---
void effectRiverFlow(CRGB color, int speed) {
uint8_t pos = millis() / speed;
for(int i=0; i<RIVER_LEN; i++) {
// Tạo sóng sin
uint8_t bright = sin8(pos + (i * 25));
CRGB c = color;
c.nscale8(bright);
ledsRiver[i] = c;
}
}

void effectFenceBlink(CRGB color) {
if ((millis() / 200) % 2 == 0) {
fill_solid(ledsFence1, FENCE_LEN, color);
fill_solid(ledsFence2, FENCE_LEN, color);
} else {
fill_solid(ledsFence1, FENCE_LEN, CRGB::Black);
fill_solid(ledsFence2, FENCE_LEN, CRGB::Black);
}
}

// 99. Waiting
void effectSineDazzle() {
uint8_t wave = beat8(30);
for(int i=0; i<FW_TOTAL_LEN; i++) ledsFW1[i] = CHSV(millis()/10, 255, sin8(wave+i*10));
for(int i=0; i<RIVER_LEN; i++) ledsRiver[i] = CHSV(millis()/10 + 100, 255, sin8(wave+i*10));
// Copy FW1 sang FW2
for(int i=0; i<FW_TOTAL_LEN; i++) ledsFW2[i] = ledsFW1[i];
}

// --- MAIN LOOP ---
void loop() {
if (cmd != lastCmd) {
lastCmd = cmd;
timer = millis();
// Reset pháo khi có lệnh mới (trừ các lệnh giữ)
if (cmd != 18 && cmd != 27) fwState = FW_FADING; 
}

// Luôn cập nhật trạng thái pháo hoa (non-blocking)
updateFireworks();

switch (cmd) {
case 0: // OFF
    fill_solid(ledsRiver, RIVER_LEN, CRGB::Black);
    fill_solid(ledsFence1, FENCE_LEN, CRGB::Black);
    fill_solid(ledsFence2, FENCE_LEN, CRGB::Black);
    fwState = FW_IDLE; 
    FastLED.clear();
    break;
    
case 99: effectSineDazzle(); break;

// --- INTRO ---
case 2: case 4: case 38: // FW Launch
    if (millis() - timer < 100 && fwState == FW_IDLE) triggerFirework(false);
    break;
    
case 6: // FW Blink
    if ((millis()/100)%2) {
        fill_solid(ledsFW1+FW_TAIL_LEN, FW_BOOM_LEN, CRGB::White);
        fill_solid(ledsFW2+FW_TAIL_LEN, FW_BOOM_LEN, CRGB::White);
    } else {
        fill_solid(ledsFW1, FW_TOTAL_LEN, CRGB::Black);
        fill_solid(ledsFW2, FW_TOTAL_LEN, CRGB::Black);
    }
    break;
    
case 7: // River Flow
    effectRiverFlow(CRGB::Cyan, 30);
    effectFenceBlink(CRGB::GreenYellow); // Tạm dùng Rainbow static????????????????????????????????????????????
    break;

// --- BODY ---
case 8: // Beat Drop: Off 1.5s -> FW + Ripple
    if (millis() - timer < 1500) {
        FastLED.clear();
    } else {
        if (fwState == FW_IDLE && millis() - timer < 1600) triggerFirework(false);
        effectRiverFlow(CRGB::Blue, 10); // Ripple nhanh
    }
    break;

case 9: case 24: effectRiverFlow(CRGB::Blue, 50); break; // Sông Blue êm

case 11: // Rock Wave -> Pháo dài
    if (fwState == FW_IDLE && (millis()/2000)%2 == 0) triggerFirework(false);
    effectRiverFlow(CRGB::Purple, 20);
    break;
    
case 14: // Chaos
    if(random8()<20) ledsFW1[random8(12)] = CRGB::White;
    if(random8()<20) ledsFW2[random8(12)] = CRGB::White;
    fadeToBlackBy(ledsFW1, 12, 50);
    fadeToBlackBy(ledsFW2, 12, 50);
    break;

// --- RAP ---
case 16: // Sông chớp mạnh
    if ((millis()/50)%2) fill_solid(ledsRiver, RIVER_LEN, CRGB::White);
    else fill_solid(ledsRiver, RIVER_LEN, CRGB::Black);
    break;
    
case 18: // FW Bloom Hold (47120)
    if (fwState == FW_IDLE && millis() - timer < 100) triggerFirework(false);
    // Logic giữ đã xử lý trong updateFireworks()
    break;
    
case 21: // Breathing (Sông thở)
    {
        uint8_t b = beatsin8(20, 80, 255);
        fill_solid(ledsRiver, RIVER_LEN, CRGB::Blue);
        for(int i=0; i<RIVER_LEN; i++) ledsRiver[i].nscale8(b);
    }
    break;
    
case 26: // Flowing Spring
    effectRiverFlow(CRGB::Green, 40);
    break;
    
case 27: // FW Hold (66160)
    if (fwState == FW_IDLE && millis() - timer < 100) triggerFirework(false);
    break;

// --- ENDING ---
case 35: // FW Short (Rap cuối)
    if (fwState == FW_IDLE && millis() - timer < 100) triggerFirework(true); // Short = true
    effectFenceBlink(CRGB::Magenta);
    break;
    
case 39: // FW Final
    if (fwState == FW_IDLE && millis() - timer < 100) triggerFirework(false);
    break;
    
case 42: // FINAL FADE (Tắt sau cùng)
    // Sông tắt rất chậm
    fadeToBlackBy(ledsRiver, RIVER_LEN, 1);
    fadeToBlackBy(ledsFW1, FW_TOTAL_LEN, 5);
    fadeToBlackBy(ledsFW2, FW_TOTAL_LEN, 5);
    fadeToBlackBy(ledsFence1, FENCE_LEN, 5);
    fadeToBlackBy(ledsFence2, FENCE_LEN, 5);
    break;

default:
    // Các lệnh flash chung
    if (cmd == 32 || cmd == 36 || cmd == 40) {
        if((millis()/40)%2) {
            fill_solid(ledsFW1, FW_TOTAL_LEN, CRGB::White);
            fill_solid(ledsFW2, FW_TOTAL_LEN, CRGB::White);
        } else {
            fill_solid(ledsFW1, FW_TOTAL_LEN, CRGB::Black);
            fill_solid(ledsFW2, FW_TOTAL_LEN, CRGB::Black);
        }
    }
    break;
}

FastLED.show();
}