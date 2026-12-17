#pragma once
#include <stdint.h>
#include <string.h>
#include <deque>
#include <string>

// TrainingCapture reads the touch on a second task while the screen is being sent.
// Here sending takes no time, so that task never runs and the queue needs no locks.
#define pdTRUE 1
#define pdPASS 1
#define portMAX_DELAY 0xFFFFFFFFu

struct HostQueue {
  size_t limit, itemSize;
  std::deque<std::string> items;
};
using QueueHandle_t = HostQueue *;
using SemaphoreHandle_t = int *;
using TaskHandle_t = int *;

static inline QueueHandle_t xQueueCreate(size_t limit, size_t itemSize) {
  return new HostQueue{limit, itemSize, {}};
}
static inline void vQueueDelete(QueueHandle_t q) { delete q; }
static inline void xQueueReset(QueueHandle_t q) { q->items.clear(); }
static inline int xQueueSend(QueueHandle_t q, const void *item, int) {
  if (q->items.size() >= q->limit) return 0;
  q->items.emplace_back((const char *)item, q->itemSize);
  return pdTRUE;
}
static inline int xQueueReceive(QueueHandle_t q, void *item, int) {
  if (q->items.empty()) return 0;
  memcpy(item, q->items.front().data(), q->itemSize);
  q->items.pop_front();
  return pdTRUE;
}
static inline SemaphoreHandle_t xSemaphoreCreateBinary() {
  static int semaphore;
  return &semaphore;
}
static inline void vSemaphoreDelete(SemaphoreHandle_t) {}
static inline void xSemaphoreTake(SemaphoreHandle_t, uint32_t) {}
static inline void xSemaphoreGive(SemaphoreHandle_t) {}
static inline int xTaskCreate(void (*)(void *), const char *, int, void *, int, TaskHandle_t *task) {
  static int dummy;
  *task = &dummy;
  return pdPASS;
}
static inline void xTaskNotifyGive(TaskHandle_t) {}
static inline void ulTaskNotifyTake(int, uint32_t) {}
static inline void vTaskDelay(int) {}
