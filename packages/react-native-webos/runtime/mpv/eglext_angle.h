// What mpv looks for in ANGLE's own EGL/eglext_angle.h beyond the header Khronos publishes: the
// function type of EGL_ANGLE_device_creation, by which it knows ANGLE's headers are there.

#pragma once

#include <EGL/eglext.h>

typedef EGLDeviceEXT(EGLAPIENTRYP PFNEGLCREATEDEVICEANGLEPROC)(EGLint device_type, void *native_device,
                                                               const EGLAttrib *attrib_list);
