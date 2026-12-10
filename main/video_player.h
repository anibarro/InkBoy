#pragma once
#include <stdbool.h>

/* Lists the .ibv files in the card's /videos folder and plays the chosen file. Returns after playback or Back;
 * false only when the screen failed. Files come from tools/video_convert.py (docs/video.md). */
bool video_player_select(void);
