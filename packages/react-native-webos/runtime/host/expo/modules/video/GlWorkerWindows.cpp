#include "GlWorker.h"

#include "SharedGlContext.h"

#include "threading/MainThread.h"

#include <EGL/egl.h>

#include <mutex>
#include <utility>
#include <vector>

namespace rnwebos::expo {

namespace {

class CurrentContext final {
 public:
  explicit CurrentContext(const SharedGlContext &context) {
    context.makeCurrent();
  }

  ~CurrentContext() {
    eglMakeCurrent(display_, draw_, read_, window_);
  }

  CurrentContext(const CurrentContext &) = delete;
  CurrentContext &operator=(const CurrentContext &) = delete;

 private:
  const EGLDisplay display_{eglGetCurrentDisplay()};
  const EGLSurface draw_{eglGetCurrentSurface(EGL_DRAW)};
  const EGLSurface read_{eglGetCurrentSurface(EGL_READ)};
  const EGLContext window_{eglGetCurrentContext()};
};

} // namespace

struct GlWorker::Work {
  explicit Work(std::unique_ptr<SharedGlContext> shared) : context(std::move(shared)) {}

  void runWaiting() {
    std::vector<Job> due;
    {
      const std::scoped_lock lock(mutex);
      due = std::exchange(waiting, {});
    }
    if (due.empty()) return;
    const CurrentContext current(*context);
    for (const auto &job : due) job();
  }

  const std::unique_ptr<SharedGlContext> context;
  std::mutex mutex;
  std::vector<Job> waiting;
};

std::unique_ptr<GlWorker> GlWorker::ofThisThread() {
  auto context = SharedGlContext::ofThisThread();
  return context != nullptr ? std::make_unique<GlWorker>(std::move(context)) : nullptr;
}

GlWorker::GlWorker(std::unique_ptr<SharedGlContext> context) : work_(std::make_shared<Work>(std::move(context))) {}

GlWorker::~GlWorker() = default;

void GlWorker::run(Job job) {
  {
    const std::scoped_lock lock(work_->mutex);
    work_->waiting.push_back(std::move(job));
  }
  runOnMainThread([weak = std::weak_ptr(work_)] {
    if (const auto work = weak.lock()) work->runWaiting();
  });
}

void GlWorker::runAndWait(const Job &job) {
  {
    const std::scoped_lock lock(work_->mutex);
    work_->waiting.push_back(job);
  }
  work_->runWaiting();
}

int GlWorker::renderNode() const {
  return work_->context->renderNode();
}

} // namespace rnwebos::expo
