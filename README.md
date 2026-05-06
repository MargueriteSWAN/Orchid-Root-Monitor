# Orchid Root Monitor

ESP32-S3-CAM based orchid root hydration monitor for water-cultured Phalaenopsis.  
基于 ESP32-S3-CAM 的水培蝴蝶兰根系含水状态监测器。

The system captures root images, extracts average RGB/HSV values, classifies root hydration into three practical states, and displays the result on an OLED screen with a simple pixel animation.  
系统通过摄像头采集根系图像，提取平均 RGB/HSV 颜色特征，将根系含水状态划分为三个实用状态，并在 OLED 屏幕上显示结果和简易像素动画。

## Features / 功能特点

- ESP32-S3-CAM based image acquisition  
  基于 ESP32-S3-CAM 的图像采集

- HSV color-based root state classification  
  基于 HSV 颜色空间的根系状态判断

- Three root hydration states: `FULL-SIP`, `ROOT-OK`, and `THIRSTY`  
  三种根系含水状态：`FULL-SIP`、`ROOT-OK` 和 `THIRSTY`

- OLED display for status, HSV values, brightness, scan count, and countdown  
  OLED 显示状态、HSV 参数、亮度、扫描次数和下次扫描倒计时

- Manual scan trigger using the BOOT button  
  可通过 BOOT 按键手动触发扫描

- Simple low-light warning page  
  内置低光照提醒页面

- Lightweight two-frame animation support  
  支持轻量级双帧动画显示

## State definition / 状态定义

| OLED label | Meaning | Color logic | Suggested action |
|---|---|---|---|
| `FULL-SIP` | Fully hydrated root | Green root with relatively high saturation | Stop soaking or keep observing |
| `ROOT-OK` | Acceptable / mildly dry | Light green or yellow-green root | No urgent watering needed |
| `THIRSTY` | Dry root | Silvery white or pale root | Soaking is recommended |

| 屏幕标签 | 中文含义 | 颜色判断逻辑 | 建议操作 |
|---|---|---|---|
| `FULL-SIP` | 喝饱水 | 根色较绿，饱和度较高 | 可以停止泡水或继续观察 |
| `ROOT-OK` | 状态正常 | 浅绿或黄绿色 | 暂时不用急着泡水 |
| `THIRSTY` | 需要喝水 | 银白色或发白 | 建议泡水 |

## Hardware / 硬件

Tested with / 已测试硬件：

- ESP32-S3-CAM board  
  ESP32-S3-CAM 开发板

- SSD1306 128 × 64 OLED display  
  SSD1306 128 × 64 OLED 屏幕


### Pin mapping / 引脚定义

| Function | Pin |
|---|---|
| OLED SDA | GPIO 42 |
| OLED SCL | GPIO 41 |
| BOOT button | GPIO 0 |
| Built-in LED | GPIO 48 |

Camera pins are defined in `firmware/orchid_root_monitor/orchid_root_monitor.ino`.  
摄像头引脚定义见 `firmware/orchid_root_monitor/orchid_root_monitor.ino`。

## Dependencies / 依赖库

Install the following libraries in Arduino IDE or PlatformIO:  
请在 Arduino IDE 或 PlatformIO 中安装以下库：

- `Adafruit GFX Library`
- `Adafruit SSD1306`
- ESP32 Arduino core with `esp_camera`

## Quick start / 快速开始

1. Clone this repository.  
   克隆本仓库。

2. Open `firmware/orchid_root_monitor/orchid_root_monitor.ino`.  
   打开 `firmware/orchid_root_monitor/orchid_root_monitor.ino`。

3. Select the correct ESP32-S3 board and port.  
   选择正确的 ESP32-S3 开发板和串口。

4. Install the required libraries.  
   安装所需依赖库。

5. Upload the firmware.  
   上传固件。

6. Place the camera toward orchid roots and press BOOT for a manual scan.  
   将摄像头对准蝴蝶兰根系，按下 BOOT 键进行手动扫描。

## Calibration / 参数校准

The main adjustable parameters are placed at the top of the firmware file.  
主要可调参数集中放在固件文件开头。

Important thresholds include:  
重要阈值包括：

- `SCAN_INTERVAL`: scan interval in milliseconds  
  扫描间隔，单位为毫秒

- `LOW_LIGHT_THRESHOLD`: minimum brightness required for reliable detection  
  低光照阈值，低于该值时显示光线不足

- `SAT_SILVER_MAX` and `VAL_SILVER_MIN`: silvery-white root detection  
  银白色根系识别阈值

- `SAT_FULL_GREEN_MIN` and `VAL_FULL_GREEN_MIN`: fully hydrated green root detection  
  饱水绿色根系识别阈值

Suggested calibration strategy:  
建议校准方法：

1. Record serial output under known root states.  
   在已知根系状态下记录串口输出。

2. Compare HSV values between hydrated green roots and dry silvery roots.  
   对比湿润绿色根和干燥银白根的 HSV 数值。

3. Adjust thresholds conservatively.  
   保守调整阈值，避免过拟合单次光照条件。

4. Re-test under stable lighting.  
   在稳定光照下重新测试。


## Limitations / 局限性

- The classification is based on average color values and does not perform semantic segmentation.  
  当前判断基于平均颜色值，不包含语义分割。

- Results are sensitive to illumination, camera angle, and background color.  
  结果会受到光照、摄像头角度和背景颜色影响。

- The current version is designed for practical monitoring rather than scientific-grade phenotyping.  
  当前版本面向实用监测，并非严格的科学表型测量系统。

