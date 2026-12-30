/*
 * VideoToolbox's pictures as textures of ANGLE, in place of mpv's file of the
 * same name, which makes them for Apple's own OpenGL.
 *
 * This file is part of mpv.
 *
 * mpv is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * mpv is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with mpv.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <dlfcn.h>

#include <CoreVideo/CoreVideo.h>
#include <IOSurface/IOSurface.h>

#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <EGL/eglext_angle.h>

#include "mpv_talloc.h"
#include "video/out/gpu/hwdec.h"
#include "video/out/opengl/ra_gl.h"
#include "hwdec_vt.h"

// The program that embeds mpv has loaded ANGLE.
#define EGL_FNS(FN) \
    FN(PFNEGLGETCURRENTDISPLAYPROC, eglGetCurrentDisplay) \
    FN(PFNEGLGETCURRENTCONTEXTPROC, eglGetCurrentContext) \
    FN(PFNEGLQUERYSTRINGPROC, eglQueryString) \
    FN(PFNEGLQUERYCONTEXTPROC, eglQueryContext) \
    FN(PFNEGLCHOOSECONFIGPROC, eglChooseConfig) \
    FN(PFNEGLGETCONFIGATTRIBPROC, eglGetConfigAttrib) \
    FN(PFNEGLCREATEPBUFFERFROMCLIENTBUFFERPROC, eglCreatePbufferFromClientBuffer) \
    FN(PFNEGLBINDTEXIMAGEPROC, eglBindTexImage) \
    FN(PFNEGLRELEASETEXIMAGEPROC, eglReleaseTexImage) \
    FN(PFNEGLDESTROYSURFACEPROC, eglDestroySurface) \
    FN(PFNEGLGETERRORPROC, eglGetError)

struct angle {
#define DECL_FN(TYPE, NAME) TYPE NAME;
    EGL_FNS(DECL_FN)
    EGLDisplay display;
    EGLConfig config;
    EGLSurface surfaces[MP_MAX_PLANES];
};

static bool angle_load(struct angle *a)
{
#define LOAD_FN(TYPE, NAME) \
    if (!(a->NAME = (TYPE)dlsym(RTLD_DEFAULT, #NAME))) \
        return false;
    EGL_FNS(LOAD_FN)
    a->display = a->eglGetCurrentDisplay();
    return a->display && a->eglGetCurrentContext();
}

static bool angle_find_config(struct angle *a)
{
    EGLint id = 0;
    EGLint count = 0;
    EGLint target = 0;
    a->eglQueryContext(a->display, a->eglGetCurrentContext(), EGL_CONFIG_ID, &id);
    EGLint wanted[] = {EGL_CONFIG_ID, id, EGL_NONE};
    if (!a->eglChooseConfig(a->display, wanted, &a->config, 1, &count) || !count)
        return false;
    a->eglGetConfigAttrib(a->display, a->config, EGL_BIND_TO_TEXTURE_TARGET_ANGLE, &target);
    return target == EGL_TEXTURE_2D;
}

static bool check_hwdec(const struct ra_hwdec *hw)
{
    if (!ra_is_gl(hw->ra_ctx->ra))
        return false;

    struct angle a = {0};
    if (!angle_load(&a)) {
        MP_VERBOSE(hw, "No ANGLE context to import VideoToolbox frames into.\n");
        return false;
    }

    const char *exts = a.eglQueryString(a.display, EGL_EXTENSIONS);
    if (!gl_check_extension(exts, "EGL_ANGLE_iosurface_client_buffer")) {
        MP_VERBOSE(hw, "ANGLE does not import an IOSurface.\n");
        return false;
    }

    return angle_find_config(&a);
}

static int mapper_init(struct ra_hwdec_mapper *mapper)
{
    struct priv *p = mapper->priv;
    GL *gl = ra_gl_get(mapper->ra);

    for (int n = 0; n < p->desc.num_planes; n++) {
        if (p->desc.planes[n]->ctype != RA_CTYPE_UNORM) {
            MP_ERR(mapper, "Format unsupported.\n");
            return -1;
        }
    }

    struct angle *a = talloc_zero(p, struct angle);
    p->interop_mapper_priv = a;
    if (!angle_load(a) || !angle_find_config(a))
        return -1;

    gl->GenTextures(MP_MAX_PLANES, p->gl_planes);
    for (int n = 0; n < p->desc.num_planes; n++) {
        gl->BindTexture(GL_TEXTURE_2D, p->gl_planes[n]);
        gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        gl->TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        gl->BindTexture(GL_TEXTURE_2D, 0);
    }

    return 0;
}

static void mapper_unmap(struct ra_hwdec_mapper *mapper)
{
    struct priv *p = mapper->priv;
    struct angle *a = p->interop_mapper_priv;

    for (int n = 0; n < p->desc.num_planes; n++) {
        ra_tex_free(mapper->ra, &mapper->tex[n]);
        if (a && a->surfaces[n]) {
            a->eglReleaseTexImage(a->display, a->surfaces[n], EGL_BACK_BUFFER);
            a->eglDestroySurface(a->display, a->surfaces[n]);
            a->surfaces[n] = NULL;
        }
    }

    CVPixelBufferRelease(p->pbuf);
    p->pbuf = NULL;
}

static bool map_plane(struct ra_hwdec_mapper *mapper, IOSurfaceRef surface, int n)
{
    struct priv *p = mapper->priv;
    struct angle *a = p->interop_mapper_priv;
    GL *gl = ra_gl_get(mapper->ra);
    const struct ra_format *fmt = p->desc.planes[n];
    int w = IOSurfaceGetWidthOfPlane(surface, n);
    int h = IOSurfaceGetHeightOfPlane(surface, n);

    GLint internal_format;
    GLenum format;
    GLenum type;
    ra_gl_get_format(fmt, &internal_format, &format, &type);

    EGLint attrs[] = {
        EGL_WIDTH, w,
        EGL_HEIGHT, h,
        EGL_IOSURFACE_PLANE_ANGLE, n,
        EGL_TEXTURE_TARGET, EGL_TEXTURE_2D,
        EGL_TEXTURE_INTERNAL_FORMAT_ANGLE, format,
        EGL_TEXTURE_FORMAT, EGL_TEXTURE_RGBA,
        EGL_TEXTURE_TYPE_ANGLE, type,
        EGL_NONE,
    };
    a->surfaces[n] = a->eglCreatePbufferFromClientBuffer(a->display,
        EGL_IOSURFACE_ANGLE, (EGLClientBuffer)surface, a->config, attrs);
    if (!a->surfaces[n])
        return false;

    gl->BindTexture(GL_TEXTURE_2D, p->gl_planes[n]);
    bool bound = a->eglBindTexImage(a->display, a->surfaces[n], EGL_BACK_BUFFER);
    gl->BindTexture(GL_TEXTURE_2D, 0);
    if (!bound)
        return false;

    struct ra_tex_params params = {
        .dimensions = 2,
        .w = w,
        .h = h,
        .d = 1,
        .format = fmt,
        .render_src = true,
        .src_linear = true,
    };
    mapper->tex[n] = ra_create_wrapped_tex(mapper->ra, &params, p->gl_planes[n]);
    return mapper->tex[n];
}

static int mapper_map(struct ra_hwdec_mapper *mapper)
{
    struct priv *p = mapper->priv;
    struct angle *a = p->interop_mapper_priv;

    p->pbuf = CVPixelBufferRetain((CVPixelBufferRef)mapper->src->planes[3]);
    IOSurfaceRef surface = CVPixelBufferGetIOSurface(p->pbuf);
    if (!surface) {
        MP_ERR(mapper, "CVPixelBuffer has no IOSurface\n");
        return -1;
    }

    for (int n = 0; n < p->desc.num_planes; n++) {
        if (!map_plane(mapper, surface, n)) {
            MP_ERR(mapper, "Cannot import plane %d: EGL error %x\n", n, a->eglGetError());
            return -1;
        }
    }

    return 0;
}

static void mapper_uninit(struct ra_hwdec_mapper *mapper)
{
    struct priv *p = mapper->priv;
    GL *gl = ra_gl_get(mapper->ra);

    gl->DeleteTextures(MP_MAX_PLANES, p->gl_planes);
}

bool vt_gl_init(const struct ra_hwdec *hw)
{
    struct priv_owner *p = hw->priv;

    if (!check_hwdec(hw))
        return false;

    p->interop_init   = mapper_init;
    p->interop_uninit = mapper_uninit;
    p->interop_map    = mapper_map;
    p->interop_unmap  = mapper_unmap;

    return true;
}
