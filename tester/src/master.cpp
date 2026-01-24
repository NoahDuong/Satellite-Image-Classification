#include <Arduino.h>
#include <Wire.h>

#define ADDR_NGANG 8
#define ADDR_DOC   9
#define ADDR_AUX   10 // Pháo hoa, Sông, Rào
#define BUTTON_PIN 0 

// --- BẢNG MÃ LỆNH (MAPPING TỪ KỊCH BẢN) ---
enum {
CMD_OFF = 0,
CMD_WAITING = 99,       // Chờ: Sine Wave Dazzle

// --- INTRO ---
CMD_INTRO_RISE = 1,     // 4050: Dọc sáng dần C1->C6
CMD_FW_LAUNCH = 2,      // 5220: Pháo nổ lên bông (Tắt ở 7000)
CMD_LEFT_RISE = 3,      // 7080: Ngang trái sáng dần L1->L5
CMD_FW_LAUNCH_2 = 4,    // 8260: Pháo nổ lần 2 (Tắt ở 10000)
CMD_RIGHT_RISE = 5,     // 10130: Ngang phải sáng dần R1->R5
CMD_FW_BLINK = 6,       // 11290: Pháo chớp rồi tắt
CMD_RIVER_FLOW = 7,     // 13150: Rào rainbow, Sông cyan chảy
CMD_BEAT_DROP = 8,      // 18050: OFF 1.5s -> Pháo nổ + Ripple

// --- BODY 1 ---
CMD_G2_FLOW = 9,        // 30170: Dọc Green2 chảy, Ngang thấp, Sông Blue
CMD_FLASH_RAINBOW = 10, // 32190: Flash Rainbow 1 nhịp ("Xí")
CMD_ROCK_WAVE = 11,     // 33120: Ngang sóng, Dọc nháy xen kẽ, Pháo dài
CMD_WARM_SLOW = 12,     // 36250: Màu ấm, chuyển động êm
CMD_BEAT_DOWN = 13,     // 38130: Dọc xuống, Ngang ra, Pháo bắn, Rainbow
CMD_CHAOS = 14,         // 39200: Chạy ngẫu nhiên, pháo chớp xen kẽ

// --- RAP 1 ---
CMD_BODY_TO_ROOF = 15,  // 42280: Thân lên mái
CMD_REVERSE_FLASH = 16, // 44080: Dọc chạy ngược, Sông chớp mạnh
CMD_BODY_ROOF_FAST = 17,// 46010: Thân lên mái nhanh
CMD_FW_BLOOM = 18,      // 47120: Pháo bung rõ (Giữ đến 49000)
CMD_DOWN_RAINBOW = 19,  // 49050: Ngang chạy trên xuống Rainbow
CMD_LAYER_WAVE = 20,    // 50150: Ngang layer wave lệch pha (Trắng/Vàng)
CMD_BREATHING = 21,     // 52070: Dọc + Sông "thở" (100%->30%->100%)
CMD_DIM_ALL = 22,       // 53180: Giảm sáng toàn bộ
CMD_BRIGHT_GREEN = 23,  // 54280: Tăng sáng, chuyển Green ("Hò ới")

// --- BODY 2 ---
CMD_NATURE_FLOW = 24,   // 57070: Dọc Green/Blue, Sông Blue êm
CMD_BRIGHT_UP = 25,     // 60230: Dọc tăng sáng, Ngang đồng bộ
CMD_FLOWING_SPRING = 26,// 63190: Rainbow Flowing Spring
CMD_FW_HOLD = 27,       // 66160: Pháo nổ, giữ sáng tới 67500
CMD_FADE_LIGHT = 28,    // 68020: Fade nhẹ tất cả
CMD_VISUALIZER = 29,    // 69130: Music Visualizer (Beat mạnh)

// --- DRUMS ---
CMD_DRUM_1 = 30,        // 83090: Dọc đánh theo trống (Đỏ/Trắng)
CMD_DRUM_2 = 31,        // 89150: Nhanh hơn, Ngang đánh trên xuống
CMD_CLIMAX_FLASH = 32,  // 95230: Flash mạnh toàn bộ

// --- RAP ENDING ---
CMD_RAP_FUN = 33,       // 101290: Ngang nháy vui
CMD_SOFT_WAVE = 34,     // 103150: Dọc wave mềm, Sông nhẹ
CMD_FW_SHORT = 35,      // 105010: Pháo bung ngắn, Rào rainbow
CMD_BEAT_FLASH = 36,    // 106200: Flash mạnh
CMD_FAST_BEAT = 37,     // 108020: Ngang đánh nhịp nhanh
CMD_FW_REPEAT = 38,     // 109250: Lặp pháo nổ (như 5220)
CMD_FW_FINAL = 39,      // 111050: Pháo bung lần cuối
CMD_FLASH_RB_END = 40,  // 112240: Flash liên tục Rainbow
CMD_SLOW_DECAY = 41,    // 115060: Flash chậm dần, giảm sáng
CMD_FINAL_FADE = 42     // 116270: Tắt dần Dọc->Ngang->Sông->Pháo
};

struct Scenario {
unsigned long timeMs;
uint8_t cmd;
};

// --- TIMELINE CHÍNH XÁC TỪNG MILIGIÂY ---
Scenario timeline[] = {
{4050,   CMD_INTRO_RISE},
{5220,   CMD_FW_LAUNCH},
{7080,   CMD_LEFT_RISE},
{8260,   CMD_FW_LAUNCH_2},
{10130,  CMD_RIGHT_RISE},
{11290,  CMD_FW_BLINK},
{13150,  CMD_RIVER_FLOW},
{18050,  CMD_BEAT_DROP}, // Logic phức tạp (Off 1.5s -> Nổ) Slave sẽ lo
{30170,  CMD_G2_FLOW},
{32190,  CMD_FLASH_RAINBOW},
{33120,  CMD_ROCK_WAVE},
{36250,  CMD_WARM_SLOW},
{38130,  CMD_BEAT_DOWN},
{39200,  CMD_CHAOS},
{42280,  CMD_BODY_TO_ROOF},
{44080,  CMD_REVERSE_FLASH},
{46010,  CMD_BODY_ROOF_FAST},
{47120,  CMD_FW_BLOOM},
{49050,  CMD_DOWN_RAINBOW},
{50150,  CMD_LAYER_WAVE},
{52070,  CMD_BREATHING},
{53180,  CMD_DIM_ALL},
{54280,  CMD_BRIGHT_GREEN},
{57070,  CMD_NATURE_FLOW},
{60230,  CMD_BRIGHT_UP},
{63190,  CMD_FLOWING_SPRING},
{66160,  CMD_FW_HOLD},
{68020,  CMD_FADE_LIGHT},
{69130,  CMD_VISUALIZER},
{83090,  CMD_DRUM_1},
{89150,  CMD_DRUM_2},
{95230,  CMD_CLIMAX_FLASH},
{101290, CMD_RAP_FUN},
{103150, CMD_SOFT_WAVE},
{105010, CMD_FW_SHORT},
{106200, CMD_BEAT_FLASH},
{108020, CMD_FAST_BEAT},
{109250, CMD_FW_REPEAT},
{111050, CMD_FW_FINAL},
{112240, CMD_FLASH_RB_END},
{115060, CMD_SLOW_DECAY},
{116270, CMD_FINAL_FADE},

{120000, CMD_OFF} // Kết thúc an toàn
};

const int EVENT_COUNT = sizeof(timeline) / sizeof(Scenario);
int currentIndex = 0;
unsigned long startTime = 0;
bool isRunning = false;

void sendCmd(uint8_t c) {
// Gửi lệnh đồng thời cho 3 Slave
Wire.beginTransmission(ADDR_NGANG); Wire.write(c); Wire.endTransmission();
Wire.beginTransmission(ADDR_DOC);   Wire.write(c); Wire.endTransmission();
Wire.beginTransmission(ADDR_AUX);   Wire.write(c); Wire.endTransmission();

Serial.printf("T: %lu | CMD: %d\n", millis() - startTime, c);
}

void setup() {
Serial.begin(115200);
Wire.begin(); // Master
pinMode(BUTTON_PIN, INPUT_PULLUP);

delay(1000); 
// Mặc định gửi lệnh Waiting (Sine Wave Dazzle)
sendCmd(CMD_WAITING); 
Serial.println("--- READY: WAITING MODE ---");
}

void loop() {
if (!isRunning) {
  // Nhấn nút BOOT để bắt đầu chạy timeline
  if (digitalRead(BUTTON_PIN) == LOW) {
    delay(50); 
    if (digitalRead(BUTTON_PIN) == LOW) {
      startTime = millis();
      isRunning = true;
      currentIndex = 0;
      Serial.println(">>> MUSIC START <<<");
    }
  }
  return;
}

// Quét timeline
if (currentIndex < EVENT_COUNT) {
  if (millis() - startTime >= timeline[currentIndex].timeMs) {
    sendCmd(timeline[currentIndex].cmd);
    currentIndex++;
  }
} else {
    // Hết bài, chờ thêm 5s rồi quay về Waiting
    if (millis() - startTime > timeline[EVENT_COUNT-1].timeMs + 5000) {
      isRunning = false;
      sendCmd(CMD_WAITING);
      Serial.println("--- FINISHED -> WAITING ---");
    }
}
}