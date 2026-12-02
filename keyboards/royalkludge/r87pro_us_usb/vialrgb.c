// VialRGB protocol (OpenRGB support) on top of VIA
#include QMK_KEYBOARD_H
#include <string.h>
#include "raw_hid.h"
extern void replaced_hid_send(uint8_t *data, uint8_t length);

#define VIALRGB_PROTOCOL_VERSION 1
#define VIAL_PROTOCOL_VERSION    6

#define CMD_SET_VALUE 0x07
#define CMD_GET_VALUE 0x08
#define CMD_VIAL      0xFE

#define VR_GET_INFO        0x40
#define VR_GET_MODE        0x41
#define VR_GET_SUPPORTED   0x42
#define VR_GET_NUMBER_LEDS 0x43
#define VR_GET_LED_INFO    0x44
#define VR_SET_MODE        0x41
#define VR_DIRECT_FASTSET  0x42

#define VR_EFFECT_OFF    0
#define VR_EFFECT_DIRECT 1
#define VR_EFFECT_SOLID  2

static const uint8_t keyboard_uid[8] = {0x52, 0x38, 0x37, 0x50, 0x52, 0x4F, 0x55, 0x53};

static RGB direct_rgb[RGB_MATRIX_LED_COUNT];

RGB vialrgb_direct_get(uint8_t i) {
    RGB c = {0, 0, 0};
    if (i < RGB_MATRIX_LED_COUNT) {
        c = direct_rgb[i];
    }
    return c;
}

static void direct_set(uint16_t i, uint8_t h, uint8_t s, uint8_t v) {
    if (i >= RGB_MATRIX_LED_COUNT) return;
    HSV hsv;
    hsv.h = h;
    hsv.s = s;
    hsv.v = v; // brightness limit is applied in the effect
    direct_rgb[i] = hsv_to_rgb(hsv);
}

bool vialrgb_command(uint8_t *data, uint8_t length) {
    if (length < 8) return false;
    uint8_t *args = &data[2];

    if (data[0] == CMD_VIAL) {
        if (data[1] != 0x00) return false; // only "get keyboard id"
        memset(data, 0, length);
        data[0] = VIAL_PROTOCOL_VERSION & 0xFF;
        data[1] = (VIAL_PROTOCOL_VERSION >> 8) & 0xFF;
        memcpy(&data[4], keyboard_uid, 8);
        data[12] = 1; // flags: VialRGB supported
        replaced_hid_send(data, length);
        return true;
    }

    if (data[0] == CMD_GET_VALUE) {
        switch (data[1]) {
            case VR_GET_INFO:
                args[0] = VIALRGB_PROTOCOL_VERSION & 0xFF;
                args[1] = VIALRGB_PROTOCOL_VERSION >> 8;
                args[2] = RGB_MATRIX_MAXIMUM_BRIGHTNESS;
                break;
            case VR_GET_MODE: {
                uint16_t mode = VR_EFFECT_SOLID;
                if (!rgb_matrix_is_enabled()) {
                    mode = VR_EFFECT_OFF;
                } else if (rgb_matrix_get_mode() == RGB_MATRIX_CUSTOM_VIALRGB_DIRECT) {
                    mode = VR_EFFECT_DIRECT;
                }
                args[0] = mode & 0xFF;
                args[1] = mode >> 8;
                args[2] = rgb_matrix_get_speed();
                args[3] = rgb_matrix_get_hue();
                args[4] = rgb_matrix_get_sat();
                args[5] = rgb_matrix_get_val();
            } break;
            case VR_GET_SUPPORTED: {
                uint16_t gt = args[0] | (args[1] << 8);
                uint8_t  n  = 0;
                memset(args, 0, length - 2);
                for (uint16_t id = VR_EFFECT_DIRECT; id <= VR_EFFECT_SOLID; id++) {
                    if (id > gt) {
                        args[n * 2]     = id & 0xFF;
                        args[n * 2 + 1] = id >> 8;
                        n++;
                    }
                }
                args[n * 2]     = 0xFF;
                args[n * 2 + 1] = 0xFF;
            } break;
            case VR_GET_NUMBER_LEDS:
                args[0] = RGB_MATRIX_LED_COUNT & 0xFF;
                args[1] = RGB_MATRIX_LED_COUNT >> 8;
                break;
            case VR_GET_LED_INFO: {
                uint16_t idx   = args[0] | (args[1] << 8);
                uint8_t  x     = 0, y = 0, flags = 0, row = 0xFF, col = 0xFF;
                if (idx < RGB_MATRIX_LED_COUNT) {
                    x     = g_led_config.point[idx].x;
                    y     = g_led_config.point[idx].y;
                    flags = g_led_config.flags[idx];
                    for (uint8_t r = 0; r < MATRIX_ROWS; r++) {
                        for (uint8_t c = 0; c < MATRIX_COLS; c++) {
                            if (g_led_config.matrix_co[r][c] == idx) {
                                row = r;
                                col = c;
                            }
                        }
                    }
                }
                if (idx >= 88 && idx < RGB_MATRIX_LED_COUNT) { // side lights: virtual cells below the keys
                    if (idx < 102) {          // 88-101: left side, column 0
                        row = MATRIX_ROWS + (idx - 88);
                        col = 0;
                    } else if (idx < 116) {   // 102-115: right side, last column
                        row = MATRIX_ROWS + (idx - 102);
                        col = MATRIX_COLS - 1;
                    } else {                  // 116-120: middle, first virtual row
                        row = MATRIX_ROWS;
                        col = 6 + (idx - 116);
                    }
                    x     = col * 14;
                    y     = 64 + (row - 5) * 10;
                    flags = 0x02;
                }
                args[0] = x;
                args[1] = y;
                args[2] = flags;
                args[3] = row;
                args[4] = col;
            } break;
            default:
                return false;
        }
        replaced_hid_send(data, length);
        return true;
    }

    if (data[0] == CMD_SET_VALUE) {
        switch (data[1]) {
            case VR_SET_MODE: {
                uint16_t mode = args[0] | (args[1] << 8);
                if (mode == VR_EFFECT_OFF) {
                    rgb_matrix_disable_noeeprom();
                } else if (mode == VR_EFFECT_DIRECT) {
                    rgb_matrix_enable_noeeprom();
                    rgb_matrix_mode_noeeprom(RGB_MATRIX_CUSTOM_VIALRGB_DIRECT);
                } else if (mode == VR_EFFECT_SOLID) {
                    rgb_matrix_enable_noeeprom();
                    rgb_matrix_mode_noeeprom(RGB_MATRIX_SOLID_COLOR);
                    rgb_matrix_set_speed_noeeprom(args[2]);
                    rgb_matrix_sethsv_noeeprom(args[3], args[4], args[5]);
                } else {
                    return false;
                }
            } break;
            case VR_DIRECT_FASTSET: {
                uint16_t first = args[0] | (args[1] << 8);
                uint8_t  count = args[2];
                if (count > 9) count = 9;
                for (uint8_t i = 0; i < count; i++) {
                    direct_set(first + i, args[3 + i * 3], args[4 + i * 3], args[5 + i * 3]);
                }
            } break;
            default:
                return false;
        }
        replaced_hid_send(data, length);
        return true;
    }

    return false;
}
