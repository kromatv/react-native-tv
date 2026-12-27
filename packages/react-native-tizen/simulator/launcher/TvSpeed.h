#pragma once

#include <thread>
#include <vector>

namespace rntizen::simulator {

/// Runs the simulator at a TV's speed on a computer that is many times faster:
/// after each stretch of processor time the calling thread, the app's main
/// loop, or the JavaScript thread takes, it waits as long as a TV would have
/// gone on with the same work. Every other thread stands for a TV's GPU or
/// video decoder and runs free. `slowness` is how many times longer a TV takes
/// than the computer the figures were read on, for the main loop then for
/// JavaScript, such as `7 9.5`; null runs at this computer's speed, with no
/// thread to return. It lasts as long as the threads it returns.
[[nodiscard]] std::vector<std::jthread> runAtTvSpeed(const char *slowness);

} // namespace rntizen::simulator
