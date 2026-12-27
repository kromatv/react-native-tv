#pragma once

#include <stdbool.h>

/* What the video planes and the window tell simulator_screen.h's caller. Safe on any thread. */
bool screenIsWatched(void);
void screenChanged(void);
