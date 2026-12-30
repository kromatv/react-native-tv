#include "Computer.h"

#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/IOKitLib.h>
#include <SystemConfiguration/SystemConfiguration.h>
#include <sys/sysctl.h>

#include <array>
#include <memory>
#include <string_view>
#include <type_traits>

namespace rnwebos {

namespace {

struct Release {
  void operator()(CFTypeRef object) const { CFRelease(object); }
};

template <typename Ref>
using Owned = std::unique_ptr<std::remove_pointer_t<Ref>, Release>;

std::string systemVersion() {
  std::array<char, 64> version{};
  auto size = version.size() - 1;
  return sysctlbyname("kern.osproductversion", version.data(), &size, nullptr, 0) == 0 ? version.data() : "";
}

/// What Apple sells this Mac as, such as `MacBook Air (13-inch, M3, 2024)`
/// (docs/reference/macos-computer.md, section 1).
std::string marketName() {
  const auto product = IORegistryEntryFromPath(kIOMainPortDefault, "IODeviceTree:/product");
  if (product == MACH_PORT_NULL) return "Mac";
  const Owned<CFTypeRef> name(IORegistryEntryCreateCFProperty(product, CFSTR("product-name"), kCFAllocatorDefault, 0));
  IOObjectRelease(product);
  if (!name || CFGetTypeID(name.get()) != CFDataGetTypeID()) return "Mac";
  const auto *data = static_cast<CFDataRef>(name.get());
  const std::string_view bytes(reinterpret_cast<const char *>(CFDataGetBytePtr(data)), static_cast<std::size_t>(CFDataGetLength(data)));
  return std::string(bytes.substr(0, bytes.find('\0')));
}

std::string givenName() {
  const Owned<CFStringRef> name(SCDynamicStoreCopyComputerName(nullptr, nullptr));
  std::array<char, 256> text{};
  if (!name || CFStringGetCString(name.get(), text.data(), text.size(), kCFStringEncodingUTF8) == FALSE) return {};
  return text.data();
}

} // namespace

Computer readComputer(const std::filesystem::path & /*root*/) {
  return {.maker = "Apple", .model = marketName(), .name = givenName(), .system = "macOS", .systemVersion = systemVersion()};
}

} // namespace rnwebos
