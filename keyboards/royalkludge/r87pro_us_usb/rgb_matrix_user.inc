// Copyright 2024 yangzheng20003 (@yangzheng20003)
// SPDX-License-Identifier: GPL-2.0-or-later

#ifdef ENABLE_RGB_MATRIX_RGBR_PLAY
RGB_MATRIX_EFFECT(RGBR_PLAY)
#    ifdef RGB_MATRIX_CUSTOM_EFFECT_IMPLS

bool RGBR_PLAY(effect_params_t *params) {
    RGB_MATRIX_USE_LIMITS(led_min, led_max);

    extern void rgbrec_play(uint8_t led_min, uint8_t led_max);
    rgbrec_play(led_min, led_max);

    return rgb_matrix_check_finished_leds(led_max);
}

#    endif // RGB_MATRIX_CUSTOM_EFFECT_IMPLS
#endif

#ifdef ENABLE_RGB_MATRIX_VIALRGB_DIRECT
RGB_MATRIX_EFFECT(VIALRGB_DIRECT)
#    ifdef RGB_MATRIX_CUSTOM_EFFECT_IMPLS

bool VIALRGB_DIRECT(effect_params_t *params) {
    RGB_MATRIX_USE_LIMITS(led_min, led_max);

    extern RGB vialrgb_direct_get(uint8_t i);
    extern uint8_t rgblight_get_val(void);
#    ifndef VIALRGB_MAX_MA_KEYS
#        define VIALRGB_MAX_MA_KEYS 300 // keys (LED 0-87) current budget
#    endif
#    ifndef VIALRGB_MAX_MA_SIDE
#        define VIALRGB_MAX_MA_SIDE 100 // side lights (LED 88-120) current budget
#    endif
    uint8_t  kval = rgb_matrix_get_val();
    uint8_t  sval = rgblight_get_val();
    uint8_t  buf[RGB_MATRIX_LED_COUNT][3];
    uint32_t sum_k = 0, sum_s = 0;
    for (uint8_t i = 0; i < RGB_MATRIX_LED_COUNT; i++) {
        RGB     c = vialrgb_direct_get(i);
        uint8_t v = (i >= 88) ? sval : kval;
        buf[i][0] = (uint16_t)c.r * v / 255;
        buf[i][1] = (uint16_t)c.g * v / 255;
        buf[i][2] = (uint16_t)c.b * v / 255;
        if (i >= 88) sum_s += buf[i][0] + buf[i][1] + buf[i][2];
        else         sum_k += buf[i][0] + buf[i][1] + buf[i][2];
    }
    uint32_t ma_k = sum_k * 20 / 255; // ~20 mA per channel at full
    uint32_t ma_s = sum_s * 20 / 255;
    uint32_t fk = 256, fs = 256;
    if (ma_k > VIALRGB_MAX_MA_KEYS) fk = (uint32_t)VIALRGB_MAX_MA_KEYS * 256 / ma_k;
    if (ma_s > VIALRGB_MAX_MA_SIDE) fs = (uint32_t)VIALRGB_MAX_MA_SIDE * 256 / ma_s;
    for (uint8_t i = led_min; i < led_max; i++) {
        uint32_t f = (i >= 88) ? fs : fk;
        rgb_matrix_set_color(i, (buf[i][0] * f) >> 8, (buf[i][1] * f) >> 8, (buf[i][2] * f) >> 8);
    }

    return rgb_matrix_check_finished_leds(led_max);
}

#    endif // RGB_MATRIX_CUSTOM_EFFECT_IMPLS
#endif
