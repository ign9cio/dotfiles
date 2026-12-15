#pragma once

typedef enum {
    BATTERY_LOW, BATTERY_CRITICAL, BATTERY_FULL,
    WIFI_ON, WIFI_OFF, BLUETOOTH_ON, BLUETOOTH_OFF
} FujiEvent;

void fuji_notify(FujiEvent event);
