#pragma once

#include <functional>
#include <memory>

namespace rnwebos::expo {

class SharedGlContext;

/// Runs OpenGL ES work one job after the other, in a context that sees the
/// textures of the window's: on a thread of its own, so that it never holds the
/// interface back, and on Windows on the main thread, since ANGLE draws for one
/// context at a time (docs/reference/windows-computer.md, section 4). Made and
/// destroyed on the main thread.
class GlWorker final {
 public:
  using Job = std::function<void()>;

  /// A worker for the window whose context is current, or null when its driver
  /// cannot share it.
  static std::unique_ptr<GlWorker> ofThisThread();
  explicit GlWorker(std::unique_ptr<SharedGlContext> context);
  /// The jobs still waiting never run.
  ~GlWorker();

  GlWorker(const GlWorker &) = delete;
  GlWorker &operator=(const GlWorker &) = delete;

  /// From any thread.
  void run(Job job);
  /// Runs `job` after those already asked for, and waits for it. Main thread only.
  void runAndWait(const Job &job);

  /// SharedGlContext's.
  int renderNode() const;

 private:
  struct Work;

  const std::shared_ptr<Work> work_;
};

} // namespace rnwebos::expo
