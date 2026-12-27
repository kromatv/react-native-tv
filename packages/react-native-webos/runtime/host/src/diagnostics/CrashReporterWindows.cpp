#include "CrashReporter.h"

#include "CrashReport.h"
#include "logging/TcpConnection.h"

#include <windows.h>

#include <unistd.h>

#include <array>
#include <atomic>
#include <bit>
#include <csignal>
#include <cstdint>

namespace rnwebos {

namespace {

constexpr int kMaxFrames = 48;

std::atomic<int> &reportSocket() {
  static constinit std::atomic<int> socket{-1};
  return socket;
}

int signalOf(DWORD code) {
  switch (code) {
    case EXCEPTION_ILLEGAL_INSTRUCTION:
    case EXCEPTION_PRIV_INSTRUCTION:
      return SIGILL;
    case EXCEPTION_INT_DIVIDE_BY_ZERO:
    case EXCEPTION_INT_OVERFLOW:
      return SIGFPE;
    default:
      return SIGSEGV;
  }
}

void send(CrashReport &crash) {
  crash.close();
  crash.writeTo(STDERR_FILENO);
  const auto text = crash.text();
  if (const int socket = reportSocket().load(); socket >= 0) sendAll(socket, text.data(), text.size());
}

std::uintptr_t &programCounter(CONTEXT &context) {
#if defined(__aarch64__)
  return context.Pc;
#else
  return context.Rip;
#endif
}

bool returnToCaller(CONTEXT &context) {
#if defined(__aarch64__)
  context.Pc = context.Lr;
  return true;
#else
  SIZE_T size = 0;
  if (!ReadProcessMemory(GetCurrentProcess(), std::bit_cast<void *>(context.Rsp), &context.Rip, sizeof(context.Rip),
                         &size)) {
    return false;
  }
  context.Rsp += sizeof(context.Rip);
  return true;
#endif
}

void addFrames(CrashReport &crash, CONTEXT context) {
  for (int index = 0; index < kMaxFrames && programCounter(context) != 0; ++index) {
    const auto address = programCounter(context);
    crash.addFrame(index, address);
    std::uintptr_t image = 0;
    auto *function = RtlLookupFunctionEntry(address, &image, nullptr);
    if (function == nullptr) {
      if (index > 0 || !returnToCaller(context)) return;
      continue;
    }
    void *handlerData = nullptr;
    std::uintptr_t frame = 0;
    RtlVirtualUnwind(UNW_FLAG_NHANDLER, image, address, function, &context, &handlerData, &frame, nullptr);
  }
}

LONG WINAPI onException(EXCEPTION_POINTERS *exception) {
  const auto &record = *exception->ExceptionRecord;
  const auto fault = record.ExceptionCode == EXCEPTION_ACCESS_VIOLATION
                         ? record.ExceptionInformation[1]
                         : std::bit_cast<std::uintptr_t>(record.ExceptionAddress);
  CrashReport crash(signalOf(record.ExceptionCode), fault);
  addFrames(crash, *exception->ContextRecord);
  send(crash);
  return EXCEPTION_CONTINUE_SEARCH;
}

void onAbort(int signal) {
  CrashReport crash(signal, 0);
  CONTEXT context;
  RtlCaptureContext(&context);
  addFrames(crash, context);
  send(crash);
}

} // namespace

void installCrashReporter() {
  SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
  SetUnhandledExceptionFilter(onException);
  std::signal(SIGABRT, onAbort);
}

void setCrashReportDescriptor(int descriptor) {
  reportSocket().store(descriptor);
}

} // namespace rnwebos
