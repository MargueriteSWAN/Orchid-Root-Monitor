// Orchid Root Monitor
// ESP32-S3-CAM based root hydration monitor for water-cultured Phalaenopsis.
// 基于 ESP32-S3-CAM 的水培蝴蝶兰根系含水状态监测器。

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "esp_camera.h"

// ============================================================
// User configuration / 用户配置
// ============================================================

// Scan interval in milliseconds.
// 扫描间隔，单位：毫秒。
#define SCAN_INTERVAL 10000

// Minimum brightness required for reliable detection.
// 低光照阈值，低于该亮度时显示光线不足。
#define LOW_LIGHT_THRESHOLD 30

// Image region used for color analysis.
// 1 = full frame; 3 = center 1/3; 4 = center 1/4.
// 图像分析区域：1 为全画面，3 为中心 1/3，4 为中心 1/4。
#define ANALYSIS_REGION 1

// HSV thresholds for three root states.
// 三状态 HSV 判断阈值。
#define HUE_GREEN_MIN       60
#define HUE_GREEN_MAX       165
#define HUE_YELLOW_MIN      35

#define SAT_SILVER_MAX      0.15f
#define VAL_SILVER_MIN      0.55f

#define SAT_FULL_GREEN_MIN  0.36f
#define VAL_FULL_GREEN_MIN  0.25f

#define SAT_OK_MIN          0.15f
#define VAL_OK_MIN          0.20f

// OLED animation area.
// OLED 动画区域。
#define ANIM_X              93
#define ANIM_Y              9
#define ANIM_W              32
#define ANIM_H              48
#define ANIM_INTERVAL       500

// ============================================================
// Hardware pins / 硬件引脚
// ============================================================

#define OLED_SDA            42
#define OLED_SCL            41
#define BUTTON_PIN          0
#define LED_PIN             48

#define PWDN_GPIO_NUM       -1
#define RESET_GPIO_NUM      -1
#define XCLK_GPIO_NUM       15
#define SIOD_GPIO_NUM       4
#define SIOC_GPIO_NUM       5
#define Y9_GPIO_NUM         16
#define Y8_GPIO_NUM         17
#define Y7_GPIO_NUM         18
#define Y6_GPIO_NUM         12
#define Y5_GPIO_NUM         10
#define Y4_GPIO_NUM         8
#define Y3_GPIO_NUM         9
#define Y2_GPIO_NUM         11
#define VSYNC_GPIO_NUM      6
#define HREF_GPIO_NUM       7
#define PCLK_GPIO_NUM       13

Adafruit_SSD1306 display(128, 64, &Wire, -1);

// ============================================================
// Data structures / 数据结构
// ============================================================

struct ColorResult {
    uint8_t avgR;
    uint8_t avgG;
    uint8_t avgB;
    float h;
    float s;
    float v;
    float brightness;
    bool lowLight;
    const char* status;
    const char* statusEN;
};

struct AnimFrames {
    const unsigned char* frame1;
    const unsigned char* frame2;
    uint8_t w;
    uint8_t h;
};

// ============================================================
// Animation frames / 动画帧
// ============================================================

static const unsigned char PROGMEM down1[] = {
  0x00,0x00,0x00,0x00,0x00,0x00,
  0x00,0x00,0x00,0x00,0x00,0x00,
  0x00,0x00,0x00,0x00,0x00,0x00,
  0x00,0x00,0x00,0x00,0x00,0x00,
  0x00,0x00,0x00,0x00,0x00,0x00,
  0x00,0x00,0x00,0x00,0x00,0x00,
  0x00,0x00,0x00,0x00,0x00,0x00,
  0x00,0x00,0x00,0x00,0x00,0x00,
  0x00,0x00,0x00,0x00,0x00,0x00,
  0x02,0x00,0x00,0x00,0x0f,0x80,
  0x00,0x00,0x14,0x40,0x00,0x00,
  0x33,0x00,0x00,0x01,0x44,0x80,
  0x00,0x00,0x89,0x40,0x00,0x00,
  0x89,0x40,0x00,0x01,0x16,0xa0,
  0x00,0x01,0x0b,0x60,0x00,0x03,
  0x04,0x00,0x00,0x01,0x00,0x00,
  0x00,0x01,0x04,0x00,0x00,0x01,
  0x4a,0x00,0x00,0x00,0x86,0x00,
  0x00,0x00,0x80,0x00,0x00,0x00,
  0x80,0x60,0x00,0x00,0x81,0xa0,
  0x00,0x00,0x42,0x40,0x00,0x00,
  0x41,0x80,0x00,0x00,0x40,0x00,
  0x00,0x07,0xf8,0x00,0x00,0x06,
  0x58,0x00,0x00,0x03,0x71,0x80,
  0x00,0x02,0x51,0x40,0x00,0x04,
  0xc8,0x80,0x00,0x08,0x44,0x00,
  0x00,0x08,0x84,0x00,0x00,0x08,
  0x84,0x00,0x00,0x08,0x04,0x00,
  0x00,0x04,0x08,0x00,0x00,0x02,
  0x10,0x00,0x00,0x01,0x20,0x00,
  0x00,0x02,0x10,0x00,0x00,0x03,
  0xf0,0x00,0x00,0x00,0x00,0x00,
};

static const unsigned char PROGMEM fine1[] = {
  0x00,0x00,0x00,0x00,0x00,0x00,
  0x0c,0x00,0x00,0x00,0x12,0x00,
  0x00,0x00,0x11,0x00,0x00,0x80,
  0x11,0x00,0x01,0x40,0x11,0xf0,
  0x03,0x60,0x79,0x08,0x04,0x90,
  0x85,0x08,0x03,0x61,0x0a,0x88,
  0x02,0xa1,0x05,0x10,0x01,0x41,
  0x0a,0xe0,0x00,0x00,0x93,0x10,
  0x00,0x00,0x64,0xe0,0x00,0x00,
  0x18,0x00,0x10,0x00,0x00,0x00,
  0x08,0x00,0x00,0x00,0x0a,0x60,
  0x00,0x00,0x04,0xe0,0x00,0x00,
  0x04,0xc0,0x00,0x00,0x1c,0x40,
  0x00,0x00,0x1a,0x80,0x00,0x00,
  0x01,0x08,0x00,0x00,0x06,0x94,
  0x00,0x00,0x07,0xd2,0x00,0x00,
  0x03,0x33,0x80,0x00,0x00,0x4a,
  0x40,0x00,0x00,0x86,0x40,0x00,
  0x00,0x85,0x80,0x00,0x00,0x7a,
  0x40,0x00,0x00,0x17,0x80,0x00,
  0x00,0x19,0x00,0x00,0x00,0x01,
  0x00,0x00,0x00,0x00,0x80,0x00,
  0x00,0x07,0xf8,0x00,0x00,0x06,
  0x58,0x00,0x00,0x03,0x70,0x00,
  0x00,0x02,0x30,0x00,0x00,0x04,
  0x28,0x00,0x00,0x08,0x24,0x00,
  0x00,0x08,0x14,0x00,0x00,0x08,
  0x04,0x00,0x00,0x08,0x04,0x00,
  0x00,0x04,0x08,0x00,0x00,0x02,
  0x10,0x00,0x00,0x01,0x20,0x00,
  0x00,0x02,0x10,0x00,0x00,0x03,
  0xf0,0x00,0x00,0x00,0x00,0x00,
};

AnimFrames animThirsty = {down1, down1, 32, 48};
AnimFrames animRootOK = {fine1, fine1, 32, 48};
AnimFrames animFullSip = {fine1, fine1, 32, 48};

AnimFrames* currentAnim = &animRootOK;
bool animFrame = false;
bool animationEnabled = true;

unsigned long lastAnimSwitch = 0;
unsigned long lastScan = 0;
int scanCount = 0;
bool firstRun = true;

// ============================================================
// Utility functions / 工具函数
// ============================================================

AnimFrames* getAnimForStatus(const char* statusEN) {
    if (strcmp(statusEN, "FULL-SIP") == 0) return &animFullSip;
    if (strcmp(statusEN, "THIRSTY") == 0) return &animThirsty;
    return &animRootOK;
}

void drawAnimFrame(bool frame2) {
    display.fillRect(ANIM_X, ANIM_Y, ANIM_W, ANIM_H, SSD1306_BLACK);

    const unsigned char* bmp = frame2 ? currentAnim->frame2 : currentAnim->frame1;
    if (bmp == NULL) return;

    int offsetX = ANIM_X + (ANIM_W - currentAnim->w) / 2;
    int offsetY = ANIM_Y + (ANIM_H - currentAnim->h) / 2;

    display.drawBitmap(offsetX, offsetY, bmp, currentAnim->w, currentAnim->h, SSD1306_WHITE);
}

void rgbToHsv(uint8_t r, uint8_t g, uint8_t b, float &h, float &s, float &v) {
    float rf = r / 255.0f;
    float gf = g / 255.0f;
    float bf = b / 255.0f;

    float maxC = max(rf, max(gf, bf));
    float minC = min(rf, min(gf, bf));
    float delta = maxC - minC;

    v = maxC;
    s = (maxC > 0) ? (delta / maxC) : 0;

    if (delta < 0.001f) {
        h = 0;
    } else if (maxC == rf) {
        h = 60.0f * fmod((gf - bf) / delta, 6.0f);
    } else if (maxC == gf) {
        h = 60.0f * ((bf - rf) / delta + 2.0f);
    } else {
        h = 60.0f * ((rf - gf) / delta + 4.0f);
    }

    if (h < 0) h += 360.0f;
}

void rgb565to888(uint16_t pixel, uint8_t &r, uint8_t &g, uint8_t &b) {
    r = (pixel >> 11) & 0x1F;
    g = (pixel >> 5) & 0x3F;
    b = pixel & 0x1F;

    r = (r << 3) | (r >> 2);
    g = (g << 2) | (g >> 4);
    b = (b << 3) | (b >> 2);
}

// ============================================================
// Image analysis / 图像分析
// ============================================================

ColorResult analyzeFrame(camera_fb_t *fb) {
    ColorResult result = {};

    uint16_t *pixels = (uint16_t*)fb->buf;
    int w = fb->width;
    int h = fb->height;

    int x1, x2, y1, y2;

    if (ANALYSIS_REGION <= 1) {
        x1 = 0;
        x2 = w;
        y1 = 0;
        y2 = h;
    } else {
        x1 = w / ANALYSIS_REGION;
        x2 = w - x1;
        y1 = h / ANALYSIS_REGION;
        y2 = h - y1;
    }

    uint32_t sumR = 0;
    uint32_t sumG = 0;
    uint32_t sumB = 0;
    int count = 0;

    int step = (ANALYSIS_REGION <= 1) ? 4 : 1;

    for (int y = y1; y < y2; y += step) {
        for (int x = x1; x < x2; x += step) {
            uint16_t raw = pixels[y * w + x];
            uint16_t pixel = (raw >> 8) | (raw << 8);

            uint8_t r, g, b;
            rgb565to888(pixel, r, g, b);

            sumR += r;
            sumG += g;
            sumB += b;
            count++;
        }
    }

    if (count == 0) count = 1;

    result.avgR = sumR / count;
    result.avgG = sumG / count;
    result.avgB = sumB / count;

    rgbToHsv(result.avgR, result.avgG, result.avgB, result.h, result.s, result.v);

    result.brightness = result.avgR * 0.299f + result.avgG * 0.587f + result.avgB * 0.114f;

    if (result.brightness < LOW_LIGHT_THRESHOLD) {
        result.lowLight = true;
        result.status = "Light too low!";
        result.statusEN = "LOW LIGHT";
        return result;
    }

    result.lowLight = false;

    bool isGreen = (result.h >= HUE_GREEN_MIN && result.h <= HUE_GREEN_MAX);
    bool isYellowGreen = (result.h >= HUE_YELLOW_MIN && result.h < HUE_GREEN_MIN);

    if (result.s < SAT_SILVER_MAX && result.v > VAL_SILVER_MIN) {
        result.status = "Need a drink!";
        result.statusEN = "THIRSTY";
    } else if (isGreen && result.s >= SAT_FULL_GREEN_MIN && result.v >= VAL_FULL_GREEN_MIN) {
        result.status = "Sippy full!";
        result.statusEN = "FULL-SIP";
    } else if ((isGreen || isYellowGreen) && result.s >= SAT_OK_MIN && result.v >= VAL_OK_MIN) {
        result.status = "Root is okay";
        result.statusEN = "ROOT-OK";
    } else {
        result.status = "Need a drink!";
        result.statusEN = "THIRSTY";
    }

    return result;
}

// ============================================================
// Display / 屏幕显示
// ============================================================

void displayResult(ColorResult &c, int scanNum, unsigned long nextScanSec) {
    animationEnabled = !c.lowLight;

    if (!c.lowLight) {
        currentAnim = getAnimForStatus(c.statusEN);
    }

    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);

    if (c.lowLight) {
        display.setTextSize(2);
        display.setCursor(4, 8);
        display.println("LOW LIGHT");

        display.setTextSize(1);
        display.setCursor(4, 32);
        display.println("Move to brighter");
        display.println("    area please!");

        display.setCursor(4, 54);
        display.printf("Lux:%.0f  #%d", c.brightness, scanNum);
    } else {
        display.setTextSize(1);

        display.setCursor(0, 0);
        display.printf("[%s]", c.statusEN);

        display.setCursor(0, 10);
        display.print(c.status);

        display.setCursor(0, 22);
        display.printf("H:%.0f", c.h);

        display.setCursor(36, 22);
        display.printf("S:%.0f%%", c.s * 100);

        display.setCursor(0, 32);
        display.printf("V:%.0f%%", c.v * 100);

        display.setCursor(36, 32);
        display.printf("L:%.0f", c.brightness);

        drawAnimFrame(animFrame);

        display.setCursor(0, 57);
        display.printf("#%d  Next:%lum%lus", scanNum, nextScanSec / 60, nextScanSec % 60);
    }

    display.display();
}

// ============================================================
// Setup / 初始化
// ============================================================

void setup() {
    Serial.begin(115200);

    unsigned long start = millis();
    while (!Serial && millis() - start < 3000) {
        delay(10);
    }

    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);

    pinMode(BUTTON_PIN, INPUT_PULLUP);

    Wire.begin(OLED_SDA, OLED_SCL);

    display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
    display.setRotation(2);
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(0, 0);

    display.println("Orchid Root Monitor");
    display.println("v3 - 3 states");
    display.println("");
    display.printf("Scan every %d min\n", SCAN_INTERVAL / 60000);
    display.println("BOOT = instant scan");
    display.println("");
    display.println("First scan in 3s...");
    display.display();

    camera_config_t config;

    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer = LEDC_TIMER_0;

    config.pin_d0 = Y2_GPIO_NUM;
    config.pin_d1 = Y3_GPIO_NUM;
    config.pin_d2 = Y4_GPIO_NUM;
    config.pin_d3 = Y5_GPIO_NUM;
    config.pin_d4 = Y6_GPIO_NUM;
    config.pin_d5 = Y7_GPIO_NUM;
    config.pin_d6 = Y8_GPIO_NUM;
    config.pin_d7 = Y9_GPIO_NUM;

    config.pin_xclk = XCLK_GPIO_NUM;
    config.pin_pclk = PCLK_GPIO_NUM;
    config.pin_vsync = VSYNC_GPIO_NUM;
    config.pin_href = HREF_GPIO_NUM;

    config.pin_sccb_sda = SIOD_GPIO_NUM;
    config.pin_sccb_scl = SIOC_GPIO_NUM;

    config.pin_pwdn = PWDN_GPIO_NUM;
    config.pin_reset = RESET_GPIO_NUM;

    config.xclk_freq_hz = 20000000;
    config.pixel_format = PIXFORMAT_RGB565;
    config.frame_size = FRAMESIZE_QVGA;
    config.fb_count = 2;
    config.fb_location = CAMERA_FB_IN_PSRAM;
    config.grab_mode = CAMERA_GRAB_LATEST;

    if (esp_camera_init(&config) != ESP_OK) {
        display.clearDisplay();
        display.setCursor(0, 0);
        display.println("CAMERA FAILED!");
        display.display();
        return;
    }

    sensor_t *s = esp_camera_sensor_get();

    if (s) {
        s->set_whitebal(s, 0);
        s->set_awb_gain(s, 0);
        s->set_exposure_ctrl(s, 1);
        s->set_gain_ctrl(s, 1);
    }

    delay(3000);
}

// ============================================================
// Main loop / 主循环
// ============================================================

void loop() {
    bool buttonPressed = (digitalRead(BUTTON_PIN) == LOW);
    unsigned long elapsed = millis() - lastScan;
    bool timeToScan = (elapsed >= SCAN_INTERVAL) || firstRun;

    if (buttonPressed || timeToScan) {
        if (buttonPressed) {
            delay(50);
            if (digitalRead(BUTTON_PIN) != LOW) return;
        }

        camera_fb_t *fb = esp_camera_fb_get();
        if (!fb) return;

        ColorResult result = analyzeFrame(fb);
        esp_camera_fb_return(fb);

        scanCount++;
        firstRun = false;
        lastScan = millis();

        displayResult(result, scanCount, SCAN_INTERVAL / 1000);

        Serial.printf(
            "#%d | R:%d G:%d B:%d | H:%.1f S:%.2f V:%.2f | Lux:%.0f | %s\n",
            scanCount,
            result.avgR,
            result.avgG,
            result.avgB,
            result.h,
            result.s,
            result.v,
            result.brightness,
            result.statusEN
        );

        if (buttonPressed) {
            while (digitalRead(BUTTON_PIN) == LOW) {
                delay(10);
            }
        }
    } else {
        if (animationEnabled && millis() - lastAnimSwitch > ANIM_INTERVAL) {
            lastAnimSwitch = millis();
            animFrame = !animFrame;

            drawAnimFrame(animFrame);
            display.display();
        }

        static unsigned long lastCountdown = 0;

        if (animationEnabled && millis() - lastCountdown > 10000) {
            lastCountdown = millis();

            unsigned long remaining = (SCAN_INTERVAL - elapsed) / 1000;

            display.fillRect(0, 57, ANIM_X - 2, 7, SSD1306_BLACK);
            display.setCursor(0, 57);
            display.printf("#%d  Next:%lum%lus", scanCount, remaining / 60, remaining % 60);
            display.display();
        }
    }

    delay(100);
}
