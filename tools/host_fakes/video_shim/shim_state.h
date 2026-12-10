#pragma once
#include <pthread.h>
#include <stdbool.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include "display_config.h"

#define SHIM_AUDIO_MAX (31250 * 12)
#define SHIM_SHOWN_MAX 4096
typedef struct {
    pthread_mutex_t lock;
    display_mode_t mode;
    _Atomic uint8_t buttons;
    unsigned event;
    bool gameplay, playing, screen_failed;
    _Atomic unsigned updates;
    unsigned pending, full_refreshes, handovers, analog_off, notices, playing_on, playing_off;
    unsigned audio_blocks, audio_dropped;
    size_t audio_count;
    int16_t audio[SHIM_AUDIO_MAX];
    char osd[48];
    unsigned osd_top, panel_row;
    /* Frame index of each picture handed to the panel, in order (the test frames carry it in byte 0). */
    int shown[SHIM_SHOWN_MAX];
    unsigned shown_count;
    void (*record)(void);
} shim_t;
extern shim_t shim;
int shim_shown_first_byte(void);
unsigned shim_gray_view_top(void);
unsigned shim_panel_byte(unsigned i);
