#pragma once

#include <windows.h>

// Windows' BYTE and boolean are one type here, and its headers describe a reference to each.
#define ____FIReference_1_BYTE_INTERFACE_DEFINED__
#include <roapi.h>
#include <windows.foundation.h>
#include <winstring.h>
#include <wrl/client.h>

#include <atomic>
#include <functional>
#include <string>
#include <utility>

namespace rnwebos {

inline std::wstring wide(const std::string &text) {
  const int length = static_cast<int>(text.size());
  std::wstring result(static_cast<std::size_t>(MultiByteToWideChar(CP_UTF8, 0, text.data(), length, nullptr, 0)), L'\0');
  MultiByteToWideChar(CP_UTF8, 0, text.data(), length, result.data(), static_cast<int>(result.size()));
  return result;
}

/// A text in the form Windows' runtime takes it, for as long as this lives.
class RuntimeText final {
 public:
  explicit RuntimeText(std::wstring text) : text_(std::move(text)) {
    WindowsCreateStringReference(text_.c_str(), static_cast<UINT32>(text_.size()), &header_, &string_);
  }
  RuntimeText(const RuntimeText &) = delete;
  RuntimeText &operator=(const RuntimeText &) = delete;

  HSTRING get() const {
    return string_;
  }

 private:
  const std::wstring text_;
  HSTRING_HEADER header_{};
  HSTRING string_{nullptr};
};

template <typename Interface>
Microsoft::WRL::ComPtr<Interface> factoryOf(const wchar_t *name) {
  Microsoft::WRL::ComPtr<Interface> factory;
  RoGetActivationFactory(RuntimeText(std::wstring(name)).get(), IID_PPV_ARGS(&factory));
  return factory;
}

/// Runs a function with the arguments of an event, on a thread of Windows'.
template <typename Sender, typename SenderInterface, typename Arguments, typename ArgumentsInterface>
class EventHandler final : public ABI::Windows::Foundation::ITypedEventHandler<Sender *, Arguments *> {
 public:
  using Run = std::function<void(ArgumentsInterface &arguments)>;

  explicit EventHandler(Run run) : run_(std::move(run)) {}
  virtual ~EventHandler() = default;

  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void **object) override {
    using Handler = ABI::Windows::Foundation::ITypedEventHandler<Sender *, Arguments *>;
    if (id != __uuidof(IUnknown) && id != __uuidof(IAgileObject) && id != __uuidof(Handler)) {
      *object = nullptr;
      return E_NOINTERFACE;
    }
    *object = this;
    AddRef();
    return S_OK;
  }
  ULONG STDMETHODCALLTYPE AddRef() override {
    return ++references_;
  }
  ULONG STDMETHODCALLTYPE Release() override {
    const ULONG left = --references_;
    if (left == 0) delete this;
    return left;
  }
  HRESULT STDMETHODCALLTYPE Invoke(SenderInterface *, ArgumentsInterface *arguments) override {
    run_(*arguments);
    return S_OK;
  }

 private:
  const Run run_;
  std::atomic<ULONG> references_{1};
};

} // namespace rnwebos
