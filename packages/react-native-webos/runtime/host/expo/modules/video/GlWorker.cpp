#include "GlWorker.h"

#include "SharedGlContext.h"

#include "threading/TaskQueueThread.h"

#include <utility>

namespace rnwebos::expo {

struct GlWorker::Work {
  explicit Work(std::unique_ptr<SharedGlContext> shared) : context(std::move(shared)) {}

  const std::unique_ptr<SharedGlContext> context;
  TaskQueueThread thread{"rn-video-frames"};
};

std::unique_ptr<GlWorker> GlWorker::ofThisThread() {
  auto context = SharedGlContext::ofThisThread();
  return context != nullptr ? std::make_unique<GlWorker>(std::move(context)) : nullptr;
}

GlWorker::GlWorker(std::unique_ptr<SharedGlContext> context) : work_(std::make_shared<Work>(std::move(context))) {
  run([work = work_.get()] { work->context->makeCurrent(); });
}

GlWorker::~GlWorker() {
  runAndWait([this] { work_->context->release(); });
}

void GlWorker::run(Job job) {
  work_->thread.runOnQueue(std::move(job));
}

void GlWorker::runAndWait(const Job &job) {
  work_->thread.runOnQueueSync(Job(job));
}

int GlWorker::renderNode() const {
  return work_->context->renderNode();
}

} // namespace rnwebos::expo
