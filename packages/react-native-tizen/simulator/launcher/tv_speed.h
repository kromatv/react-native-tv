/// Runs the app at a TV's speed on a computer that is many times faster.

#pragma once

/// How many times longer a TV takes than the computer the figures were read on,
/// for the work of each of the app's two threads.
typedef struct {
  double mainLoop;
  double javascript;
} TvSlowness;

/// Slows the calling thread, the app's main loop, and the JavaScript thread
/// once it starts: after each stretch of processor time they take, they wait as
/// long as a TV would have gone on with the same work. Every other thread
/// stands for a TV's GPU or video decoder and runs free.
void tvSpeedStart(TvSlowness slowness);
