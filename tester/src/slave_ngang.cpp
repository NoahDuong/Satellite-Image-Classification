#include <FastLED.h>
#include <Wire.h>

#define I2C_ADDR 8
#define NUM_STRIPS 10
#define LEDS_PER_STRIP 4
#define TOTAL_LEDS (NUM_STRIPS * LEDS_PER_STRIP)

// --- PIN MAPPING ---
// Left Building (Bottom -> Top)
#define P_L1 32
#define P_L2 33
#define P_L3 25
#define P_L4 26
#define P_L5 27

// Right Building (Bottom -> Top)
#define P_R1 14
#define P_R2 12
#define P_R3 13
#define P_R4 15
#define P_R5 4

CRGB leds[TOTAL_LEDS];
volatile uint8_t cmd = 0;
uint8_t lastCmd = 0;
unsigned long timer = 0;

void receiveEvent(int howMany) { 
if (Wire.available()) cmd = Wire.read(); 
}

void setup() {
// Mapping logic: 
// 0-19: Left (0-3:L1, 4-7:L2 ... 16-19:L5)
// 20-39: Right (20-23:R1 ... 36-39:R5)

// Left
FastLED.addLeds<WS2812B, P_L1, GRB>(leds, 0, 4);
FastLED.addLeds<WS2812B, P_L2, GRB>(leds, 4, 4);
FastLED.addLeds<WS2812B, P_L3, GRB>(leds, 8, 4);
FastLED.addLeds<WS2812B, P_L4, GRB>(leds, 12, 4);
FastLED.addLeds<WS2812B, P_L5, GRB>(leds, 16, 4);

// Right
FastLED.addLeds<WS2812B, P_R1, GRB>(leds, 20, 4);
FastLED.addLeds<WS2812B, P_R2, GRB>(leds, 24, 4);
FastLED.addLeds<WS2812B, P_R3, GRB>(leds, 28, 4);
FastLED.addLeds<WS2812B, P_R4, GRB>(leds, 32, 4);
FastLED.addLeds<WS2812B, P_R5, GRB>(leds, 36, 4);

FastLED.setBrightness(120);
Wire.begin(I2C_ADDR);
Wire.onReceive(receiveEvent);
}

// --- PRIMITIVES (HÀM VẼ CƠ BẢN) ---

// Tô màu 1 tầng cụ thể (0-4: Trái, 5-9: Phải)
void drawLayer(int layerIdx, CRGB color) {
if (layerIdx < 0 || layerIdx > 9) return;
int startIdx = layerIdx * 4;
fill_solid(leds + startIdx, 4, color);
}

// Tô màu toàn bộ
void fillAll(CRGB color) {
fill_solid(leds, TOTAL_LEDS, color);
}

// --- HIỆU ỨNG KỊCH BẢN ---

// 3. Left Rise: Sáng dần trái từ dưới lên
void effectLeftRise() {
int progress = (millis() - timer) / 300; // Tốc độ mọc
for(int i=0; i<5; i++) {
if(i <= progress) drawLayer(i, CRGB(255, 140, 50)); // Cam ấm
}
}

// 5. Right Rise: Sáng dần phải từ dưới lên
void effectRightRise() {
// Giữ nguyên bên trái sáng
for(int i=0; i<5; i++) drawLayer(i, CRGB(255, 140, 50));

int progress = (millis() - timer) / 300;
for(int i=0; i<5; i++) {
if(i <= progress) drawLayer(5+i, CRGB(255, 140, 50));
}
}

// 11. Rock Wave: Sóng đánh từ R5 -> L5 (Ngang qua mặt tiền)
void effectRockWave() {
// Map logic: R5(9)->R1(5) -> L1(0)->L5(4)
// Thứ tự index logic để sóng chạy: 9,8,7,6,5, 0,1,2,3,4
int order[] = {9, 8, 7, 6, 5, 0, 1, 2, 3, 4};
uint8_t wavePos = (millis() / 80) % 15; // Chu kỳ 15 bước

fadeToBlackBy(leds, TOTAL_LEDS, 60); // Fade nền

for(int i=0; i<10; i++) {
// Tạo vệt sáng dài 3 đơn vị
if (i >= wavePos - 2 && i <= wavePos) {
drawLayer(order[i], CRGB::Purple); // Màu tím Rock
}
}
}

// 19. Down Rainbow: Chạy từ trên xuống (L5/R5 -> L1/R1)
void effectDownRainbow() {
uint8_t hue = millis() / 10;
int pos = (millis() / 100) % 5; // 0->4
int actualRow = 4 - pos; // 4->0 (Trên xuống)

fadeToBlackBy(leds, TOTAL_LEDS, 40);
drawLayer(actualRow, CHSV(hue, 255, 255));     // Trái
drawLayer(5 + actualRow, CHSV(hue, 255, 255)); // Phải
}

// 20. Layer Wave: Lệch pha Trắng/Vàng
void effectLayerWave() {
uint8_t t = beat8(40);
for(int i=0; i<5; i++) {
// Lệch pha giữa các tầng
uint8_t bright = sin8(t + (i * 40));
CRGB c = (i % 2 == 0) ? CRGB::Gold : CRGB::White;

// Áp dụng cho cả trái và phải
CRGB finalColor = c; finalColor.nscale8(bright);
drawLayer(i, finalColor);
drawLayer(i+5, finalColor);
}
}

// 99. Waiting (Sine Wave Dazzle)
void effectSineDazzle() {
uint8_t wave = beat8(30);
for(int i=0; i<TOTAL_LEDS; i++) {
leds[i] = CHSV((millis()/10)+(i*5), 255, sin8(wave + (i*10)));
}
}

// --- MAIN LOOP ---
void loop() {
if (cmd != lastCmd) { lastCmd = cmd; timer = millis(); FastLED.clear(); }

switch (cmd) {
case 0: FastLED.clear(); break;
case 99: effectSineDazzle(); break;

// --- INTRO ---
case 3: effectLeftRise(); break;
case 5: effectRightRise(); break;
// Các lệnh 6,7,8 giữ nguyên trạng thái sáng của Intro (hoặc tắt tùy ngữ cảnh)
case 6: case 7: fillAll(CRGB(255, 140, 50)); break; 

case 8: // Beat Drop: Tắt 1.5s rồi mới Flash
if(millis() - timer > 1500) {
if((millis()/100)%2) fillAll(CRGB::Red); else FastLED.clear();
} else FastLED.clear();
break;

// --- BODY ---
case 9: fillAll(CRGB(0, 50, 0)); break; // Sáng thấp Green
case 10: fillAll(CRGB::White); break; // Flash Xí

case 11: effectRockWave(); break; // Rock Wave R->L
case 12: fillAll(CRGB(200, 150, 50)); break; // Warm Slow

case 13: // Chạy ra với màu cầu vồng đổi theo thời gian
{
int pos = (millis() / 60) % 5;
// Tạo một biến màu cầu vồng dựa trên thời gian
uint8_t hue = millis() / 20; 
CRGB rainbowColor = CHSV(hue, 255, 255);

FastLED.clear();
drawLayer(pos, rainbowColor);
drawLayer(pos + 5, rainbowColor);
}
break;


case 14: // Chaos
if(random8()<100) leds[random16(TOTAL_LEDS)] = CHSV(random8(), 255, 255);
fadeToBlackBy(leds, TOTAL_LEDS, 10);
break;

// --- RAP ---
case 19: effectDownRainbow(); break; // Trên xuống
case 20: effectLayerWave(); break;   // Lệch pha
case 22: fillAll(CRGB(20,20,20)); break; // Dim

case 25: // Bright Up (Đồng bộ Dọc)
fillAll(CRGB::White); 
break;

// --- ENDING ---
case 31: // Drum 2 (Đánh trên xuống)
effectDownRainbow(); 
break;

case 33: // Rap Fun (Nháy màu tươi)
if((millis()/100)%2) {
for(int i=0; i<10; i++) drawLayer(i, CHSV(random8(), 150, 255));
} else fadeToBlackBy(leds, TOTAL_LEDS, 50);
break;

case 37: // Fast Beat
if((millis()/50)%2) fillAll(CRGB::Cyan); else FastLED.clear();
break;

case 42: // FINAL FADE (Tắt sau Dọc)
// Dọc tắt nhanh (5), Ngang tắt vừa (2)
fadeToBlackBy(leds, TOTAL_LEDS, 2); 
break;

default:
// Flash chung cho các lệnh beat/climax
if (cmd == 4 || cmd == 32 || cmd == 36 || cmd == 40) {
if((millis()/40)%2) fillAll(CRGB::White); else FastLED.clear();
} 
// Fade out cho lệnh 41
else if(cmd == 41) fadeToBlackBy(leds, TOTAL_LEDS, 5);
break;
}

FastLED.show();
}