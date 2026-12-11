/**************************************************************************\
 * BSD 3-Clause License
 *
 * Copyright (c) 2023-2026, Fabrizio Morciano
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this
 * list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 * this list of conditions and the following disclaimer in the documentation
 * and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its
 * contributors may be used to endorse or promote products derived from
 * this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
\**************************************************************************/


#include "Inventor/Wx/SoWxOffscreen.h"
#include "Inventor/Wx/widgets/SoWxGLArea.h"

#include "sowxdefs.h"

#include <Inventor/C/basic.h>
#include <Inventor/errors/SoDebugError.h>

#include <cstdlib>
#include <cstring>

/* __COIN__ is also defined by thirdparty/Inventor/C/basic.h in OIV builds */
#if defined(__COIN__) && !defined(HAVE_OIV) && !defined(_WIN32)
#define SOWX_HAVE_OFFSCREEN_CALLBACKS 1
#else
#define SOWX_HAVE_OFFSCREEN_CALLBACKS 0
#endif

#if SOWX_HAVE_OFFSCREEN_CALLBACKS

#include <Inventor/system/gl.h>
#include <Inventor/C/glue/gl.h>
#include <Inventor/elements/SoGLCacheContextElement.h>
#include <wx/glcanvas.h>

#ifndef GL_FRAMEBUFFER
#define GL_FRAMEBUFFER 0x8D40
#endif
#ifndef GL_RENDERBUFFER
#define GL_RENDERBUFFER 0x8D41
#endif
#ifndef GL_COLOR_ATTACHMENT0
#define GL_COLOR_ATTACHMENT0 0x8CE0
#endif
#ifndef GL_DEPTH_ATTACHMENT
#define GL_DEPTH_ATTACHMENT 0x8D00
#endif
#ifndef GL_STENCIL_ATTACHMENT
#define GL_STENCIL_ATTACHMENT 0x8D20
#endif
#ifndef GL_FRAMEBUFFER_COMPLETE
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#endif
#ifndef GL_DEPTH24_STENCIL8
#define GL_DEPTH24_STENCIL8 0x88F0
#endif
#ifndef GL_DEPTH_COMPONENT24
#define GL_DEPTH_COMPONENT24 0x81A6
#endif
#ifndef GL_MAX_RENDERBUFFER_SIZE
#define GL_MAX_RENDERBUFFER_SIZE 0x84E8
#endif

namespace {

    bool installed = false;
    cc_glglue_offscreen_cb_functions callbacks;

    // Coin 4.0 (cc_glglue_context_max_dimensions() in glue/gl.cpp) reads
    // the handle returned by create_offscreen as its own GLX context data
    // (struct glxglue_contextdata, in glxglue_context_pbuffer_max()), also
    // when the callbacks are set. The handle therefore starts with a block
    // laid out as that struct, all zero: Coin reads "not a pbuffer" and
    // skips the GLX query. The trailing padding is a safety margin.
    struct GlxContextDataLayout {
        void * visinfo;
        void * glxcontext;
        unsigned int width, height;
        unsigned long pixmap;
        unsigned long glxpixmap;
        void * storeddisplay;
        unsigned long storeddrawable;
        void * storedcontext;
        int pbuffer;                 // must stay 0 (FALSE)
        void * display;
        void * fbconfig;
        unsigned char padding[64];
    };

    // An offscreen context: either made with wxWidgets (wxGLContext and a
    // framebuffer object) or, as a fallback, the native one of Coin.
    struct OffscreenContext {
        GlxContextDataLayout coinview;  // must be the first member
        unsigned int width;
        unsigned int height;
        void * native;             // Coin context, when used as fallback
        wxGLContext * context;     // created at the first make_current
        SoWxGLArea * area;         // the GL area the context is current on
        SoWxGLArea * previous;     // SoWx context current before ours
        const cc_glglue * glue;
        GLuint fbo;
        GLuint color;
        GLuint depth;

        OffscreenContext(unsigned int w, unsigned int h)
            : width(w), height(h), native(NULL), context(NULL), area(NULL),
              previous(NULL), glue(NULL), fbo(0), color(0), depth(0) {
            std::memset(&coinview, 0, sizeof(coinview));
        }
    };

    // Calls the native Coin implementation: the callbacks are removed while
    // it runs, so that Coin uses its own code.
    class NativeScope {
    public:
        NativeScope() { cc_glglue_context_set_offscreen_cb_functions(NULL); }
        ~NativeScope() { cc_glglue_context_set_offscreen_cb_functions(&callbacks); }
    };

    bool
    isAlive(SoWxGLArea * area) {
        const std::vector<SoWxGLArea*> & areas = SoWxGLArea::instances();
        for (size_t i = 0; i < areas.size(); i++) {
            if (areas[i] == area) return true;
        }
        return false;
    }

    // A GL area whose window is realized: the offscreen context is made
    // current on its drawable (the drawing goes to the framebuffer object).
    SoWxGLArea *
    findArea(SoWxGLArea * preferred) {
        if (preferred && isAlive(preferred) && preferred->IsShownOnScreen())
            return preferred;
        const std::vector<SoWxGLArea*> & areas = SoWxGLArea::instances();
        for (size_t i = 0; i < areas.size(); i++) {
            if (areas[i]->IsShownOnScreen()) return areas[i];
        }
        return NULL;
    }

    void
    deleteFramebuffer(OffscreenContext * ctx) {
        if (!ctx->glue) return;
        if (ctx->fbo) cc_glglue_glDeleteFramebuffers(ctx->glue, 1, &ctx->fbo);
        if (ctx->color) cc_glglue_glDeleteRenderbuffers(ctx->glue, 1, &ctx->color);
        if (ctx->depth) cc_glglue_glDeleteRenderbuffers(ctx->glue, 1, &ctx->depth);
        ctx->fbo = ctx->color = ctx->depth = 0;
    }

    bool
    createFramebuffer(OffscreenContext * ctx) {
        const cc_glglue * glue = ctx->glue;
        GLint maxsize = 0;
        glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &maxsize);
        if ((GLint) ctx->width > maxsize || (GLint) ctx->height > maxsize) {
            // Coin retries with smaller tiles
            return false;
        }

        cc_glglue_glGenFramebuffers(glue, 1, &ctx->fbo);
        cc_glglue_glBindFramebuffer(glue, GL_FRAMEBUFFER, ctx->fbo);

        cc_glglue_glGenRenderbuffers(glue, 1, &ctx->color);
        cc_glglue_glBindRenderbuffer(glue, GL_RENDERBUFFER, ctx->color);
        cc_glglue_glRenderbufferStorage(glue, GL_RENDERBUFFER, GL_RGBA8,
                                        ctx->width, ctx->height);
        cc_glglue_glFramebufferRenderbuffer(glue, GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                                            GL_RENDERBUFFER, ctx->color);

        // depth and stencil; depth only if the driver refuses the pair
        cc_glglue_glGenRenderbuffers(glue, 1, &ctx->depth);
        cc_glglue_glBindRenderbuffer(glue, GL_RENDERBUFFER, ctx->depth);
        cc_glglue_glRenderbufferStorage(glue, GL_RENDERBUFFER, GL_DEPTH24_STENCIL8,
                                        ctx->width, ctx->height);
        cc_glglue_glFramebufferRenderbuffer(glue, GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                                            GL_RENDERBUFFER, ctx->depth);
        cc_glglue_glFramebufferRenderbuffer(glue, GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT,
                                            GL_RENDERBUFFER, ctx->depth);
        if (cc_glglue_glCheckFramebufferStatus(glue, GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            cc_glglue_glFramebufferRenderbuffer(glue, GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT,
                                                GL_RENDERBUFFER, 0);
            cc_glglue_glRenderbufferStorage(glue, GL_RENDERBUFFER, GL_DEPTH_COMPONENT24,
                                            ctx->width, ctx->height);
            cc_glglue_glFramebufferRenderbuffer(glue, GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                                                GL_RENDERBUFFER, ctx->depth);
        }
        cc_glglue_glBindRenderbuffer(glue, GL_RENDERBUFFER, 0);

        if (cc_glglue_glCheckFramebufferStatus(glue, GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            cc_glglue_glBindFramebuffer(glue, GL_FRAMEBUFFER, 0);
            deleteFramebuffer(ctx);
            return false;
        }
        return true;
    }

    // Makes the wxGLContext of ctx current (creating it if needed).
    bool
    makeContextCurrent(OffscreenContext * ctx) {
        SoWxGLArea * area = findArea(ctx->area);
        if (!area) return false;
        if (!ctx->context) ctx->context = new wxGLContext(area);
        if (!ctx->context->IsOK() || !area->SetCurrent(*ctx->context)) return false;
        ctx->area = area;
        // the SoWx context is no longer current
        SoWxGLArea::setCurrentArea(NULL);
        return true;
    }

    // --- callbacks for Coin -----------------------------------------------

    cc_glglue_offscreen_data
    create_offscreen(unsigned int width, unsigned int height) {
        OffscreenContext * ctx = new OffscreenContext(width, height);
        if (!findArea(NULL)) {
#if defined(SOWX_COIN_HAS_EGL)
            // No realized GL area and Coin built with EGL: no context. The
            // EGL offscreen context of Coin 4.0 crashes
            // (eglglue_context_create_offscreen() reads the size from its
            // context data before it allocates it); Coin then reports that
            // it cannot render, as without a GL area on screen.
            delete ctx;
            return NULL;
#else
            // no realized GL area yet: the native Coin context
            NativeScope native;
            ctx->native = cc_glglue_context_create_offscreen(width, height);
            if (!ctx->native) {
                delete ctx;
                return NULL;
            }
#endif
        }
        return ctx;
    }

    SbBool
    make_current(cc_glglue_offscreen_data data) {
        OffscreenContext * ctx = static_cast<OffscreenContext *>(data);
        if (ctx->native) {
            NativeScope native;
            return cc_glglue_context_make_current(ctx->native);
        }

        ctx->previous = SoWxGLArea::currentArea();
        if (!makeContextCurrent(ctx)) return FALSE;

        if (!ctx->glue) {
            // The glue holds only the GL entry points: one instance for all
            // the offscreen contexts (Coin 4.0 never frees a glue instance).
            static uint32_t glueid = 0;
            if (glueid == 0) glueid = SoGLCacheContextElement::getUniqueCacheContext();
            ctx->glue = cc_glglue_instance(glueid);
            if (!ctx->glue || !cc_glglue_has_framebuffer_objects(ctx->glue)) {
#if SOWX_DEBUG
                SoDebugError::postWarning("SoWxOffscreen::make_current",
                                          "no framebuffer objects in the GL driver");
#endif
                ctx->glue = NULL;
                return FALSE;
            }
        }
        if (ctx->fbo == 0 && !createFramebuffer(ctx)) return FALSE;

        cc_glglue_glBindFramebuffer(ctx->glue, GL_FRAMEBUFFER, ctx->fbo);
        glDrawBuffer(GL_COLOR_ATTACHMENT0);
        glReadBuffer(GL_COLOR_ATTACHMENT0);
        glViewport(0, 0, ctx->width, ctx->height);
        return TRUE;
    }

    void
    reinstate_previous(cc_glglue_offscreen_data data) {
        OffscreenContext * ctx = static_cast<OffscreenContext *>(data);
        if (ctx->native) {
            NativeScope native;
            cc_glglue_context_reinstate_previous(ctx->native);
            return;
        }
        if (ctx->glue) cc_glglue_glBindFramebuffer(ctx->glue, GL_FRAMEBUFFER, 0);
        // make current again the SoWx context that was current before
        if (ctx->previous && isAlive(ctx->previous)) ctx->previous->makeCurrent();
        ctx->previous = NULL;
    }

    void
    destruct(cc_glglue_offscreen_data data) {
        OffscreenContext * ctx = static_cast<OffscreenContext *>(data);
        if (ctx->native) {
            NativeScope native;
            cc_glglue_context_destruct(ctx->native);
        }
        else if (ctx->context) {
            SoWxGLArea * previous = SoWxGLArea::currentArea();
            if (ctx->fbo && makeContextCurrent(ctx)) {
                cc_glglue_glBindFramebuffer(ctx->glue, GL_FRAMEBUFFER, 0);
                deleteFramebuffer(ctx);
                if (previous && isAlive(previous)) previous->makeCurrent();
            }
            delete ctx->context;
        }
        delete ctx;
    }

} // namespace

#endif // SOWX_HAVE_OFFSCREEN_CALLBACKS

void
SoWxOffscreen::install(void) {
#if SOWX_HAVE_OFFSCREEN_CALLBACKS
    if (installed) return;
    const char * env = std::getenv("SOWX_OFFSCREEN");
    if (env && std::strcmp(env, "native") == 0) return;

    callbacks.create_offscreen = create_offscreen;
    callbacks.make_current = make_current;
    callbacks.reinstate_previous = reinstate_previous;
    callbacks.destruct = destruct;
    cc_glglue_context_set_offscreen_cb_functions(&callbacks);
    installed = true;
#endif
}

void
SoWxOffscreen::uninstall(void) {
#if SOWX_HAVE_OFFSCREEN_CALLBACKS
    if (!installed) return;
    cc_glglue_context_set_offscreen_cb_functions(NULL);
    installed = false;
#endif
}

// Coin 4.0 asks the maximum off-screen size (cc_glglue_context_max_dimensions(),
// through CoinOffscreenGLCanvas::getMaxTileSize()) once per process and
// caches the answer, also a failed one. Asked with no GL area on screen,
// create_offscreen() has no context (or only the native one of Coin), the
// size stays zero and every later SoOffscreenRenderer::render() fails,
// also once GL areas are shown. Ask it at the first expose of a GL area.
void
SoWxOffscreen::areaShown(void) {
#if SOWX_HAVE_OFFSCREEN_CALLBACKS
    static bool asked = false;
    if (asked || !installed || !findArea(NULL)) return;
    asked = true;
    unsigned int width = 0, height = 0;
    cc_glglue_context_max_dimensions(&width, &height);
#endif
}

bool
SoWxOffscreen::isInstalled(void) {
#if SOWX_HAVE_OFFSCREEN_CALLBACKS
    return installed;
#else
    return false;
#endif
}
