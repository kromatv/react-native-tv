#pragma once

#include <doctest/doctest.h>

#include <Ecore_Evas.h>
#include <Evas.h>

namespace rntizen::testing {

/// A canvas a text field can take the keyboard on, with no window on screen.
class Canvas final {
 public:
  Canvas() {
    static const bool initialized = ecore_evas_init() > 0;
    REQUIRE(initialized);
    canvas_ = ecore_evas_buffer_new(100, 100);
  }
  ~Canvas() {
    ecore_evas_free(canvas_);
  }
  Canvas(const Canvas &) = delete;
  Canvas &operator=(const Canvas &) = delete;

  Evas *evas() const {
    return ecore_evas_get(canvas_);
  }

 private:
  Ecore_Evas *canvas_;
};

} // namespace rntizen::testing
