#include "deepsleep.h"
#include "pin_config.h"
#include <Arduino.h>
#include <driver/gpio.h>
#include <esp_sleep.h>

void deepSleep(uint32_t seconds) {
  // Pins are let go in deep sleep: this one would leave the amplifier on.
  digitalWrite(PA, LOW);
  gpio_hold_en((gpio_num_t)PA);
  gpio_deep_sleep_hold_en();
  while (digitalRead(PWR_SENSE_PIN) == PWR_SENSE_PRESSED) delay(5);  // or it would start at once
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);             // those of the light sleep
  if (seconds) esp_sleep_enable_timer_wakeup((uint64_t)seconds * 1000000);
  esp_sleep_enable_ext1_wakeup_io(1ULL << PWR_SENSE_PIN, ESP_EXT1_WAKEUP_ANY_HIGH);
  esp_deep_sleep_start();
}

bool startedByButton() { return esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT1; }
