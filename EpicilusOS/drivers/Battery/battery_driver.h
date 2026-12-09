#ifndef BATTERY_DRIVER_H
#define BATTERY_DRIVER_H

#include <stdint.h>
#include <stdbool.h>

void battery_driver_init(void);
uint8_t get_battery_level(void);
bool is_battery_charging(void);
uint16_t get_battery_voltage(void);

#endif

