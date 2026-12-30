#pragma once

#include <functional>

namespace rnwebos::expo {

/// Runs `task` on one of a few background threads shared by every Expo module
/// and view, the way Expo runs an AsyncFunction off the JavaScript thread. A
/// task that throws is logged.
void runInBackground(std::function<void()> task);

/// The same for a task that waits for a server, on threads of its own: a slow
/// one holds up nothing else, and more of them wait at once.
void runDownload(std::function<void()> task);

} // namespace rnwebos::expo
