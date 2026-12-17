#pragma once
enum gpio_num_t : int {};
enum gpio_int_type_t { GPIO_INTR_LOW_LEVEL, GPIO_INTR_HIGH_LEVEL, GPIO_INTR_NEGEDGE, GPIO_INTR_ANYEDGE };
static inline void gpio_wakeup_enable(gpio_num_t, gpio_int_type_t) {}
static inline void gpio_wakeup_disable(gpio_num_t) {}
static inline void gpio_intr_enable(gpio_num_t) {}
static inline void gpio_intr_disable(gpio_num_t) {}
static inline void gpio_set_intr_type(gpio_num_t, gpio_int_type_t) {}
