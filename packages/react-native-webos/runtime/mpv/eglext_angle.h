// What mpv needs of ANGLE's own EGL/eglext_angle.h beyond the header Khronos publishes: the
// function type of EGL_ANGLE_device_creation, by which it knows ANGLE's headers are there, and
// EGL_ANGLE_iosurface_client_buffer, which hwdec_mac_gl.c uses.

#pragma once

#include <EGL/eglext.h>

typedef EGLDeviceEXT(EGLAPIENTRYP PFNEGLCREATEDEVICEANGLEPROC)(EGLint device_type, void *native_device,
                                                               const EGLAttrib *attrib_list);

#define EGL_IOSURFACE_ANGLE 0x3454
#define EGL_IOSURFACE_PLANE_ANGLE 0x345A
#define EGL_TEXTURE_TYPE_ANGLE 0x345C
#define EGL_TEXTURE_INTERNAL_FORMAT_ANGLE 0x345D
#define EGL_BIND_TO_TEXTURE_TARGET_ANGLE 0x348D
