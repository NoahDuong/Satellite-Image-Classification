#include <FastLED.h>
#include <Wire.h>

#define I2C_ADDR 9
#define NUM_COLS 6
#define LEDS_PER_COL 12
#define NUM_LEDS (NUM_COLS * LEDS_PER_COL)

// Mapping GPIO (C1 -> C6 từ Trái qua Phải)
// Hãy chắc chắn thứ tự này đúng với thực tế để hiệu ứng chạy đúng chiều
#define PIN_C1 13
#define PIN_C2 12
#define PIN_C3 14
#define PIN_C4 27
#define PIN_C5 26
#define PIN_C6 25

CRGB leds[NUM_LEDS];
volatile uint8_t cmd = 0;
uint8_t lastCmd = 0; // Để phát hiện lệnh mới

// Biến hỗ trợ hiệu ứng
unsigned long timer = 0;
int step = 0;

void receiveEvent(int howMany) { 
if (Wire.available()) cmd = Wire.read(); 
}

void setup() {
// Cấu hình FastLED song song (Parallel Output)
FastLED.addLeds<WS2812B, PIN_C1, GRB>(leds, 0, 12);
FastLED.addLeds<WS2812B, PIN_C2, GRB>(leds, 12, 12);
FastLED.addLeds<WS2812B, PIN_C3, GRB>(leds, 24, 12);
FastLED.addLeds<WS2812B, PIN_C4, GRB>(leds, 36, 12);
FastLED.addLeds<WS2812B, PIN_C5, GRB>(leds, 48, 12);
FastLED.addLeds<WS2812B, PIN_C6, GRB>(leds, 60, 12);

FastLED.setBrightness(150);

Wire.begin(I2C_ADDR);
Wire.onReceive(receiveEvent);

// Test khởi động
fill_solid(leds, NUM_LEDS, CRGB::Red);
FastLED.show(); delay(500); FastLED.clear(); FastLED.show();
}

// --- CÁC HÀM VẼ CƠ BẢN (PRIMITIVES) ---

// Tô màu toàn bộ tòa nhà theo cấu trúc Thân/Mái
void drawBuilding(CRGB bodyColor, CRGB roofColor) {
for(int i=0; i<NUM_COLS; i++) {
  fill_solid(leds + (i*12), 9, bodyColor);     // Thân
  fill_solid(leds + (i*12) + 9, 3, roofColor); // Mái
}
}

// Tô màu một cột cụ thể
void drawCol(int colIdx, CRGB color) {
if (colIdx >= 0 && colIdx < NUM_COLS) {
  fill_solid(leds + (colIdx * 12), 12, color);
}
}

// --- CÁC HIỆU ỨNG PHỨC TẠP THEO TIMELINE ---

// 1. Intro Rise (Sáng dần từng cột)
void effectIntroRise() {
// Mỗi 200ms sáng thêm 1 cột
int currentC = (millis() - timer) / 200;
if (currentC > NUM_COLS) currentC = NUM_COLS;

for(int i=0; i<currentC; i++) {
  drawCol(i, CRGB(255, 140, 50)); // Vàng cam ấm
}
}

// 9. Green Flow (Dòng sông đứng)
void effectVerticalFlow(CRGB color) {
uint8_t wave = beat8(30); // Tốc độ chảy
for(int i=0; i<NUM_COLS; i++) {
  for(int j=0; j<12; j++) {
    // Tạo sóng chạy dọc trục Y (j)
    uint8_t bright = sin8(wave + (j * 20));
    leds[i*12 + j] = color;
    leds[i*12 + j].nscale8(bright);
  }
}
}

// 15. Body To Roof (Rap: Lên thân, xong rồi lên hoa)
void effectBodyToRoof() {
// Chu kỳ 1s: 0-700ms sáng Thân, 700-1000ms sáng Mái
unsigned long t = millis() % 1000;
if (t < 700) {
  drawBuilding(CRGB::Gold, CRGB::Black); // Chỉ sáng thân
} else {
  drawBuilding(CRGB::Gold, CRGB::Red);   // Sáng cả mái
}
}

// 21. Breathing (Thở: 100% -> 30% -> 100%)
void effectBreathing() {
// beatsin8(BPM, min, max)
uint8_t b = beatsin8(20, 80, 255); // Min 80 (~30%), Max 255
drawBuilding(CRGB(0, 255, 100), CRGB::White); // Màu Green/White

// Áp dụng độ sáng toàn cục (Global Brightness tạm thời)
// Lưu ý: FastLED.setBrightness là toàn cục, nên ta dùng scale
for(int i=0; i<NUM_LEDS; i++) leds[i].nscale8(b);
}

// 30. Drum (Đánh trống ngẫu nhiên Đỏ/Trắng)
void effectDrum() {
if (millis() - timer > 100) { // Tốc độ trống
  timer = millis();
  FastLED.clear();
  int rCol = random8(NUM_COLS);
  CRGB color = random8(2) ? CRGB::Red : CRGB::White;
  drawCol(rCol, color);
}
}

// 99. Waiting (Sine Wave Dazzle)
void effectSineDazzle() {
uint8_t wave = beat8(30);
for(int i=0; i<NUM_LEDS; i++) {
  uint8_t hue = (millis()/10) + (i*5);
  leds[i] = CHSV(hue, 255, sin8(wave + (i*10)));
}
}

// --- MAIN LOOP ---
void loop() {
// Xử lý chuyển đổi lệnh (Reset timer khi có lệnh mới)
if (cmd != lastCmd) {
  lastCmd = cmd;
  timer = millis();
  step = 0;
  FastLED.clear(); // Xóa sạch khi đổi hiệu ứng
}

// Router xử lý lệnh
switch (cmd) {
  case 0: FastLED.clear(); break; // OFF
  case 99: effectSineDazzle(); break; // WAITING

  // --- INTRO ---
  case 1: effectIntroRise(); break; // Sáng dần C1->C6
  case 2: case 4: case 6: case 7: // Giữ trạng thái sáng của Intro
      drawBuilding(CRGB(255, 140, 50), CRGB(255, 140, 50)); 
      break;
  
  // --- BODY ---
  case 9: effectVerticalFlow(CRGB::Green); break; // Green Flow
  case 11: // Rock Wave (Nháy xen kẽ)
      if ((millis()/100)%2) {
        for(int i=0; i<NUM_COLS; i+=2) drawCol(i, CRGB::Purple);
      } else {
        for(int i=1; i<NUM_COLS; i+=2) drawCol(i, CRGB::Orange);
      }
      break;
  
  case 12: drawBuilding(CRGB(255, 100, 50), CRGB(200, 200, 0)); break; // Warm Slow
  
case 13: // Beat Down (Đổi màu theo thời gian)
  {
    int pos = 11 - ((millis() / 50) % 12);
    uint8_t hue = millis() / 20; // Màu sẽ tự tăng dần theo thời gian
    FastLED.clear();
    for(int i = 0; i < NUM_COLS; i++) {
      leds[i * 12 + pos] = CHSV(hue, 255, 255);
    }
  }
  break;


  case 14: // Chaos (Ngẫu nhiên)
      if(random8()<50) leds[random16(NUM_LEDS)] = CHSV(random8(), 255, 255);
      fadeToBlackBy(leds, NUM_LEDS, 20);
      break;

  // --- RAP ---
  case 15: effectBodyToRoof(); break; // Thân -> Mái
  case 16: effectVerticalFlow(CRGB::Red); break; // Chạy ngược/mạnh (Tạm dùng Flow đỏ)
  case 17: // Body Roof Fast
      if ((millis()/100)%2) drawBuilding(CRGB::Gold, CRGB::Black);
      else drawBuilding(CRGB::Black, CRGB::Red);
      break;
  
  case 21: effectBreathing(); break; // Thở 100->30->100
  
  case 23: case 24: // Green Nature
      drawBuilding(CRGB::DarkGreen, CRGB::Cyan); 
      break;
      
  case 25: drawBuilding(CRGB::White, CRGB::White); break; // Bright Max

  // --- ENDING ---
  case 30: effectDrum(); break; // Trống 1
  case 32: // Climax Flash
      if ((millis()/40)%2) fill_solid(leds, NUM_LEDS, CRGB::White);
      else FastLED.clear();
      break;
      
  case 34: effectVerticalFlow(CRGB::SkyBlue); break; // Wave mềm
  
  case 42: // FINAL FADE (Tắt đầu tiên)
      fadeToBlackBy(leds, NUM_LEDS, 5); // Tắt khá nhanh
      break;

  default:
      // Các lệnh không định nghĩa riêng cho Dọc thì giữ màu nền nhẹ hoặc tắt
      if (cmd > 0 && cmd < 99) fadeToBlackBy(leds, NUM_LEDS, 10);
      break;
}

FastLED.show();
}