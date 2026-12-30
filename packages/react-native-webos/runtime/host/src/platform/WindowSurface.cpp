#include "WindowSurface.h"

#include "include/core/SkColorSpace.h"
#include "include/gpu/ganesh/GrBackendSurface.h"
#include "include/gpu/ganesh/SkSurfaceGanesh.h"
#include "include/gpu/ganesh/gl/GrGLBackendSurface.h"

namespace rnwebos {

namespace {

constexpr unsigned int kRgba8 = 0x8058;

} // namespace

sk_sp<SkSurface> windowSurface(GrDirectContext &gpu, PixelSize size) {
  const GrGLFramebufferInfo framebuffer{.fFBOID = 0, .fFormat = kRgba8};
  const auto target = GrBackendRenderTargets::MakeGL(size.width, size.height, 0, 0, framebuffer);
  return SkSurfaces::WrapBackendRenderTarget(
      &gpu, target, kBottomLeft_GrSurfaceOrigin, kRGBA_8888_SkColorType, SkColorSpace::MakeSRGB(), nullptr);
}

} // namespace rnwebos
