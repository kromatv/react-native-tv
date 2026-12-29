#include "EmulatedInput.h"

#include <dlfcn.h>
#include <poll.h>

#include <bit>
#include <chrono>
#include <cstdint>
#include <memory>

namespace rnwebos {

namespace {

// KEY_UNKNOWN of linux/input-event-codes.h: a key code no keymap gives a meaning.
constexpr std::uint32_t kKey = 240;
constexpr std::chrono::seconds kPatience{1};

struct Context;
struct Event;
struct Seat;
struct Device;

/// The part of libei used here, as `libei.h` of version 1 declares it.
struct Api {
  enum EventType : int { SeatAdded = 3, DeviceResumed = 8 };
  static constexpr int kKeyboard = 1 << 2;

  Context *(*newSender)(void *data){nullptr};
  Context *(*unref)(Context *){nullptr};
  void (*configureName)(Context *, const char *name){nullptr};
  int (*setupBackendSocket)(Context *, const char *path){nullptr};
  int (*getFd)(Context *){nullptr};
  void (*dispatch)(Context *){nullptr};
  Event *(*getEvent)(Context *){nullptr};
  std::uint64_t (*now)(Context *){nullptr};
  EventType (*eventType)(Event *){nullptr};
  Seat *(*eventSeat)(Event *){nullptr};
  Device *(*eventDevice)(Event *){nullptr};
  Event *(*eventUnref)(Event *){nullptr};
  void (*bindCapabilities)(Seat *, ...){nullptr};
  void (*startEmulating)(Device *, std::uint32_t sequence){nullptr};
  void (*stopEmulating)(Device *){nullptr};
  void (*key)(Device *, std::uint32_t code, bool pressed){nullptr};
  void (*frame)(Device *, std::uint64_t time){nullptr};
};

template <typename Function>
bool bind(void *library, const char *name, Function &function) {
  function = std::bit_cast<Function>(dlsym(library, name));
  return function != nullptr;
}

const Api *loadApi() {
  void *library = dlopen("libei.so.1", RTLD_NOW | RTLD_LOCAL);
  if (library == nullptr) return nullptr;
  static Api api;
  const bool complete =
      bind(library, "ei_new_sender", api.newSender) && bind(library, "ei_unref", api.unref) &&
      bind(library, "ei_configure_name", api.configureName) &&
      bind(library, "ei_setup_backend_socket", api.setupBackendSocket) && bind(library, "ei_get_fd", api.getFd) &&
      bind(library, "ei_dispatch", api.dispatch) && bind(library, "ei_get_event", api.getEvent) &&
      bind(library, "ei_now", api.now) && bind(library, "ei_event_get_type", api.eventType) &&
      bind(library, "ei_event_get_seat", api.eventSeat) && bind(library, "ei_event_get_device", api.eventDevice) &&
      bind(library, "ei_event_unref", api.eventUnref) &&
      bind(library, "ei_seat_bind_capabilities", api.bindCapabilities) &&
      bind(library, "ei_device_start_emulating", api.startEmulating) &&
      bind(library, "ei_device_stop_emulating", api.stopEmulating) &&
      bind(library, "ei_device_keyboard_key", api.key) && bind(library, "ei_device_frame", api.frame);
  return complete ? &api : nullptr;
}

void press(const Api &api, Context *context, Device *device) {
  api.startEmulating(device, 1);
  for (const bool pressed : {true, false}) {
    api.key(device, kKey, pressed);
    api.frame(device, api.now(context));
  }
  api.stopEmulating(device);
  api.dispatch(context);
}

/// True once the keyboard the compositor gave has been used.
bool answer(const Api &api, Context *context, Event *event) {
  switch (api.eventType(event)) {
    case Api::SeatAdded:
      api.bindCapabilities(api.eventSeat(event), Api::kKeyboard, nullptr);
      return false;
    case Api::DeviceResumed:
      press(api, context, api.eventDevice(event));
      return true;
    default:
      return false;
  }
}

bool answerAll(const Api &api, Context *context) {
  api.dispatch(context);
  bool pressed = false;
  while (auto *event = api.getEvent(context)) {
    pressed = answer(api, context, event) || pressed;
    api.eventUnref(event);
  }
  return pressed;
}

} // namespace

bool emulateActivity(const std::string &socket) {
  static const Api *const api = loadApi();
  if (api == nullptr) return false;
  const std::unique_ptr<Context, Context *(*)(Context *)> context(api->newSender(nullptr), api->unref);
  if (context == nullptr) return false;
  api->configureName(context.get(), "react-native-tv");
  if (api->setupBackendSocket(context.get(), socket.c_str()) != 0) return false;
  const auto deadline = std::chrono::steady_clock::now() + kPatience;
  pollfd waiting{.fd = api->getFd(context.get()), .events = POLLIN, .revents = 0};
  while (!answerAll(*api, context.get())) {
    const auto left =
        std::chrono::duration_cast<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now());
    if (left.count() <= 0 || poll(&waiting, 1, static_cast<int>(left.count())) <= 0) return false;
  }
  return true;
}

} // namespace rnwebos
