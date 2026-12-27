#pragma once

/* The picture of the simulated TV: its video plane, and the app's window over it. */

#include <Ecore_Evas.h>

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  int width;
  int height;
} SimulatorSize;

/// The size RN_TIZEN_SIMULATOR_SCREEN_SIZE names, such as `1280x720`, else 1920x1080.
SimulatorSize simulatorScreenSize(void);

/// The app's window, or NULL while it has none. Main thread only.
Ecore_Evas *simulatorWindow(void);

/// Draws the screen in `pixels`, 0xffRRGGBB each and `stride` of them a line,
/// with the latest picture of each video that plays. Main thread only.
void simulatorScreenDraw(uint32_t *pixels, int stride);

/// While somebody watches, every picture of a video is drawn as it comes, and
/// simulatorScreenDraw waits for none. Main thread only.
void simulatorScreenWatch(bool watched);

/// Counts the pictures drawn for a watched screen, the app's and the videos'.
unsigned simulatorScreenChanges(void);

#ifdef __cplusplus
}
#endif
