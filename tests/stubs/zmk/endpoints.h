#pragma once
#include <zephyr/device.h>
enum zmk_transport { ZMK_TRANSPORT_USB, ZMK_TRANSPORT_BLE };
struct zmk_endpoint_instance { enum zmk_transport transport; struct { uint8_t profile_index; } ble; };
struct zmk_endpoint_instance zmk_endpoints_selected(void);
