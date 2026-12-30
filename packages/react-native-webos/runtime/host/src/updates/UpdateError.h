#pragma once

#include <stdexcept>

namespace rnwebos {

/// An update that is not taken; its message says why.
class UpdateError final : public std::runtime_error {
 public:
  using std::runtime_error::runtime_error;
};

} // namespace rnwebos
