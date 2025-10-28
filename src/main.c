/*
 * Copyright (c) 2025 Siratul Islam
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/display.h>
#include <zephyr/logging/log.h>
#include <string.h>
#include "font_5x7.h"

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

#define DISPLAY_WIDTH  32
#define DISPLAY_HEIGHT 16
#define CHAR_WIDTH 6
#define SCROLL_SPEED_MS 50

static uint8_t display_buffer[DISPLAY_WIDTH * DISPLAY_HEIGHT / 8];
static const char *scroll_text = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

static void draw_char(uint8_t *buf, uint8_t c, int x, int y)
{
    int char_idx = -1;

    if (c >= '0' && c <= '9') {
        char_idx = c - '0';
    } else if (c >= 'A' && c <= 'Z') {
        char_idx = 10 + (c - 'A');
    } else if (c >= 'a' && c <= 'z') {
        char_idx = 10 + (c - 'a');
    } else if (c == ' ') {
        return;
    }

    if (char_idx < 0) {
        return;
    }

    for (int col = 0; col < 5; col++) {
        uint8_t column_data = font_5x7[char_idx][col];
        for (int row = 0; row < 7; row++) {
            if (column_data & (1 << row)) {
                int px = x + col;
                int py = y + row;
                if (px >= 0 && px < DISPLAY_WIDTH && py >= 0 && py < DISPLAY_HEIGHT) {
                    int byte_idx = (py * DISPLAY_WIDTH + px) / 8;
                    int bit_idx = 7 - (px % 8);
                    buf[byte_idx] |= (1 << bit_idx);
                }
            }
        }
    }
}

static void draw_text(uint8_t *buf, const char *text, int x_offset, int y)
{
    int x = x_offset;
    const char *p = text;

    while (*p) {
        if (x > -CHAR_WIDTH && x < DISPLAY_WIDTH) {
            draw_char(buf, *p, x, y);
        }
        x += CHAR_WIDTH;
        p++;
    }
}

int main(void)
{
    const struct device *display = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));
    struct display_buffer_descriptor buf_desc;
    struct display_capabilities caps;
    int x_pos = DISPLAY_WIDTH;
    int text_len = strlen(scroll_text);
    int text_width = text_len * CHAR_WIDTH;

    LOG_INF("HUB12 Display Demo Starting...");

    if (!device_is_ready(display)) {
        LOG_ERR("Display device not ready");
        return -ENODEV;
    }

    display_get_capabilities(display, &caps);
    LOG_INF("Display: %dx%d", caps.x_resolution, caps.y_resolution);

    buf_desc.buf_size = sizeof(display_buffer);
    buf_desc.width = DISPLAY_WIDTH;
    buf_desc.height = DISPLAY_HEIGHT;
    buf_desc.pitch = DISPLAY_WIDTH;

    display_set_brightness(display, 128);

    while (1) {
        memset(display_buffer, 0, sizeof(display_buffer));

        draw_text(display_buffer, scroll_text, x_pos, 4);

        if (display_write(display, 0, 0, &buf_desc, display_buffer) != 0) {
            LOG_ERR("Display write failed");
        }

        x_pos--;

        if (x_pos < -text_width) {
            x_pos = DISPLAY_WIDTH;
        }

        k_sleep(K_MSEC(SCROLL_SPEED_MS));
    }

    return 0;
}