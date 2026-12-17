#pragma once

// Pin map for the Waveshare ESP32-S3-Touch-AMOLED-1.75 family.
// Original 1.75: official hardware reference + pin_config.h in
//   github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75
// 1.75C: official pin_config.h + schematic in
//   github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75C
//   (examples/arduino/libraries/board_config/pin_config.h)


#define XPOWERS_CHIP_AXP2101

// Shared: 466x466 CO5300 over QSPI, CST9217 over I2C, ES8311 + amp, AXP2101
#define LCD_SDIO0 4
#define LCD_SDIO1 5
#define LCD_SDIO2 6
#define LCD_SDIO3 7
#define LCD_SCLK  38
#define LCD_CS    12
#define LCD_WIDTH  466
#define LCD_HEIGHT 466

#define IIC_SDA 15
#define IIC_SCL 14
#define TP_INT  11

#define I2S_BCK_IO 9
#define I2S_DI_IO  10
#define I2S_WS_IO  45
#define I2S_DO_IO  8
#define PA         46

  // 1.75C — verified against Waveshare pin_config.h and the official schematic
  #define LCD_RESET  1
  #define TP_RESET   2
  #define I2S_MCK_IO 16
  // PWR button: Key2 → AXP2101 PWRON (4 s hardware power-off) and SYS_OUT → GPIO3
  // (high while pressed, low while released; 10k pull-up on the board).
  // BOOT / Key1 is GPIO0 (active-low strapping pin; input only at runtime).
  #define BOOT_BUTTON_PIN   0
  #define PWR_SENSE_PIN     3
  #define PWR_SENSE_PRESSED HIGH
  #define BOARD_NAME "ESP32-S3-Touch-AMOLED-1.75C"

// Frecuencia de gfx->begin(): QSPI a 80MHz (el flush del framebuffer es el
// cuello de botella del fps; a 40MHz ~56ms por frame).
#define DISPLAY_BEGIN_HZ 80000000

// Tactil CST9217
#define TOUCH_ADDR 0x5A

// Capacidades de la placa: el firmware degrada lo que valga 0.
