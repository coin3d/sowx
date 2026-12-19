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

#include "Inventor/Wx/SoWxGLWidget.h"
#include "Inventor/Wx/SoWxGLWidgetP.h"
#include "Inventor/Wx/widgets/SoWxGLArea.h"
#include "sowxdefs.h"
#include "Inventor/Wx/SoAny.h"

SOWX_OBJECT_ABSTRACT_SOURCE(SoWxGLWidget);

#define PRIVATE(obj) ((obj)->pimpl)
#define PUBLIC(obj) ((obj)->pub)

SoWxGLWidget::SoWxGLWidget(wxWindow* const parent ,
                           const char * const name ,
                           const SbBool embed ,
                           const int glmodes ,
                           const SbBool build):
        inherited(parent, name, embed),
        waitForExpose(true),
        drawToFrontBuffer(false) {

    PRIVATE(this) = new SoWxGLWidgetP(this);
    PRIVATE(this)->initGLModes(glmodes);

    PRIVATE(this)->glSize = SbVec2s(0, 0);
    PRIVATE(this)->glSizeUnscaled = SbVec2s(0, 0);
    PRIVATE(this)->wasresized = false;

    PRIVATE(this)->glparent = NULL;
    PRIVATE(this)->currentglwidget = NULL;
    PRIVATE(this)->previousglwidget = NULL;
    PRIVATE(this)->currentglarea = NULL;
    PRIVATE(this)->previousglarea = NULL;

    if (! build) {
        return;
    }

    this->setClassName("SoWxGLWidget");
    wxWindow* parent_widget = this->getParentWidget();
    wxWindow* widget = this->buildWidget(parent_widget);
    this->setBaseWidget(widget);
}

SoWxGLWidget::~SoWxGLWidget() {

    if (PRIVATE(this)->glcontextregistered) {
        // SoContextHandler::destructingContext() is not called: the GL
        // objects go away with the wxGLContext, and Coin 4.0 does not free
        // its per-context data (cc_glglue) after that call, leaking more
        // than it frees.
        SoAny::si()->unregisterGLContext((void *)this);
    }

    delete PRIVATE(this);
}

// The border is the space around the GL area in the sizer of its parent.
void
SoWxGLWidget::setBorder(const SbBool enable) {
    PRIVATE(this)->borderthickness = enable ? SoWxGLWidgetP::BORDER_THICKNESS : 0;
    PRIVATE(this)->applyBorder();
}

void
SoWxGLWidget::setQuadBufferStereo(const SbBool enable) {
    SoWxGLArea::GLFormat f = PRIVATE(this)->gl_attributes;
    SoWxGLArea::setGLFeature(f, WX_GL_STEREO, enable ? true : false);
    PRIVATE(this)->changeGLFormat(f);
}

SbBool
SoWxGLWidget::isQuadBufferStereo(void) const {
    return (SoWxGLArea::isGLFeatureAvailable(PRIVATE(this)->gl_attributes,
                                             WX_GL_STEREO));
}

void
SoWxGLWidget::setGLSize(const SbVec2s size){
    if (size == PRIVATE(this)->glSize) return;
    PRIVATE(this)->glSize = size;
    PRIVATE(this)->glSizeUnscaled = size;
}

#ifndef DOXYGEN_SKIP_THIS
namespace {

template <typename T>
T
toSbVec2(const wxSize& wx_size) {
    return (T(wx_size.GetX(), wx_size.GetY()));
}

} // namespace
#endif // DOXYGEN_SKIP_THIS

SbVec2s
SoWxGLWidget::getGLSize(void) const{
    return (PRIVATE(this)->glSize);
}

float
SoWxGLWidget::getGLAspectRatio(void) const{
    if (!PRIVATE(this)->currentglwidget.get()) return (1.0f);
    SbVec2f v2(toSbVec2<SbVec2f>(PRIVATE(this)->currentglwidget->GetSize()));
    if (v2[1] <= 0.0f) return (1.0f);
    return ( v2[0] /v2[1] );
}

SbBool
SoWxGLWidget::isRGBMode(void){
    const bool rgb_mode = SoWxGLArea::isGLFeatureAvailable(PRIVATE(this)->gl_attributes,
                                                                WX_GL_RGBA);
    return (rgb_mode);
}

void
SoWxGLWidget::glLockNormal(void){
    // after the user closed the window the weak reference is NULL: do
    // nothing instead of crashing (MEM-01)
    if (!PRIVATE(this)->currentglarea.get()) return;
    PRIVATE(this)->currentglarea->makeCurrent();
}

void
SoWxGLWidget::glUnlockNormal(void){
    // do nothing
}

// Overlay planes are not supported: wxGLCanvas has no overlay, and the
// current OpenGL drivers do not provide them. hasOverlayGLArea() is FALSE,
// so the render areas never draw the overlay scene graph, and there is no
// overlay context to make current.
void
SoWxGLWidget::glLockOverlay(void){
}

void
SoWxGLWidget::glUnlockOverlay(void){
}

void
SoWxGLWidget::glSwapBuffers(void){
    if (PRIVATE(this)->currentglarea)
        PRIVATE(this)->currentglarea->SwapBuffers();
}

void
SoWxGLWidget::glFlushBuffer(void){
    glFlush();
}

SbBool
SoWxGLWidget::glScheduleRedraw(void){
    // the contract (SoGuiGLWidgetCommon.cpp.in) is: returning FALSE makes
    // the caller call redraw() immediately; TRUE without scheduling leaves
    // a direct subclass without redraws (C-10)
    return (FALSE);
}

SbBool
SoWxGLWidget::isBorder(void) const{
    return (PRIVATE(this)->borderthickness ? true : false);
}

void
SoWxGLWidget::setDoubleBuffer(const SbBool enable){
    SoWxGLArea::GLFormat f = PRIVATE(this)->gl_attributes;
    SoWxGLArea::setGLFeature(f, WX_GL_DOUBLEBUFFER, enable ? true : false);
    PRIVATE(this)->changeGLFormat(f);
}

SbBool
SoWxGLWidget::isDoubleBuffer(void) const{
    const bool double_buffer = SoWxGLArea::isGLFeatureAvailable(PRIVATE(this)->gl_attributes,
                                                                WX_GL_DOUBLEBUFFER);
    return (double_buffer);
}

void
SoWxGLWidget::setDrawToFrontBufferEnable(const SbBool enable){
    drawToFrontBuffer = enable;
}

SbBool
SoWxGLWidget::isDrawToFrontBufferEnable(void) const{
    return (drawToFrontBuffer);
}

void
SoWxGLWidget::setAccumulationBuffer(const SbBool enable){
    SoWxGLArea::GLFormat f = PRIVATE(this)->gl_attributes;
    SoWxGLArea::setGLFeature(f, WX_GL_MIN_ACCUM_RED, enable ? true : false, 8);
    SoWxGLArea::setGLFeature(f, WX_GL_MIN_ACCUM_GREEN, enable ? true : false, 8);
    SoWxGLArea::setGLFeature(f, WX_GL_MIN_ACCUM_BLUE, enable ? true : false, 8);
    PRIVATE(this)->changeGLFormat(f);
}

SbBool
SoWxGLWidget::getAccumulationBuffer(void) const{
    return (SoWxGLArea::isGLFeatureAvailable(PRIVATE(this)->gl_attributes,
                                             WX_GL_MIN_ACCUM_RED));
}

void
SoWxGLWidget::setStencilBuffer(const SbBool enable){
    SoWxGLArea::GLFormat f = PRIVATE(this)->gl_attributes;
    SoWxGLArea::setGLFeature(f, WX_GL_STENCIL_SIZE, enable ? true : false, 8);
    PRIVATE(this)->changeGLFormat(f);
}

SbBool
SoWxGLWidget::getStencilBuffer(void) const{
    return (SoWxGLArea::isGLFeatureAvailable(PRIVATE(this)->gl_attributes,
                                             WX_GL_STENCIL_SIZE));
}

void
SoWxGLWidget::setAlphaChannel(const SbBool enable){
    SoWxGLArea::GLFormat f = PRIVATE(this)->gl_attributes;
    SoWxGLArea::setGLFeature(f, WX_GL_MIN_ALPHA, enable ? true : false, 8);
    PRIVATE(this)->changeGLFormat(f);
}

SbBool
SoWxGLWidget::getAlphaChannel(void) const{
    return (SoWxGLArea::isGLFeatureAvailable(PRIVATE(this)->gl_attributes,
                                             WX_GL_MIN_ALPHA));
}

// Overlay planes are not supported (see glLockOverlay()): the request is
// refused with a warning, and isOverlayRender() stays FALSE.
void
SoWxGLWidget::setOverlayRender(const SbBool onoff){
    if (!onoff) return;
    static bool warned = false;
    if (!warned) {
        warned = true;
        SoDebugError::postWarning("SoWxGLWidget::setOverlayRender",
                                  "overlay planes are not supported by SoWx: "
                                  "the overlay scene graph is not drawn");
    }
}

SbBool
SoWxGLWidget::isOverlayRender(void) const{
    return (FALSE);
}

// Multisampling: numsamples samples per pixel; 0 or 1 turns it off.
void
SoWxGLWidget::setSampleBuffers(const int numsamples){
    const bool enable = numsamples > 1;
    SoWxGLArea::GLFormat f = PRIVATE(this)->gl_attributes;
    SoWxGLArea::setGLFeature(f, WX_GL_SAMPLE_BUFFERS, enable, 1);
    SoWxGLArea::setGLFeature(f, WX_GL_SAMPLES, enable, numsamples);
    PRIVATE(this)->changeGLFormat(f);
}

int
SoWxGLWidget::getSampleBuffers(void) const{
    return (SoWxGLArea::getGLFeatureValue(PRIVATE(this)->gl_attributes,
                                          WX_GL_SAMPLES));
}

wxWindow*
SoWxGLWidget::getGLWidget(void) const{
    return (PRIVATE(this)->currentglwidget.get());
}

wxWindow*
SoWxGLWidget::getNormalWidget(void) const{
    return (this->getGLWidget());
}

// no overlay planes (see glLockOverlay())
wxWindow*
SoWxGLWidget::getOverlayWidget(void) const{
    return (NULL);
}

SbBool
SoWxGLWidget::hasOverlayGLArea(void) const{
    return (FALSE);
}

SbBool
SoWxGLWidget::hasNormalGLArea(void) const{
    bool res = (PRIVATE(this)->currentglarea &&
                PRIVATE(this)->currentglarea->context() != 0);
    return (res);
}

// no overlay planes (see glLockOverlay())
unsigned long
SoWxGLWidget::getOverlayTransparentPixel(void){
    return (0);
}

void
SoWxGLWidget::processEvent(wxEvent& WXUNUSED(event)){
    // Nothing is done here for the SoWxGLWidget, as realize, resize and
    // expose events are caught by explicitly attaching signal callbacks
    // to the widget.
}

wxWindow *
SoWxGLWidget::buildWidget(wxWindow* parent) {
    assert(parent !=0 && "parent can not be null");
    PRIVATE(this)->glparent = parent;
    return (PRIVATE(this)->buildGLWidget());
}

// no overlay planes (see glLockOverlay()): nothing to draw
void
SoWxGLWidget::redrawOverlay(void){
}

void
SoWxGLWidget::initGraphic(void){
    this->glLockNormal();
    // Need to set this explicitly when running on top of Open Inventor,
    // as it seems to have been forgotten there.
    // This code should be invoked from SoWxRenderArea::initGraphics()
    glEnable(GL_DEPTH_TEST);
    this->glUnlockNormal();
}
// no overlay planes (see glLockOverlay()): nothing to initialize
void
SoWxGLWidget::initOverlayGraphic(void){
}

void
SoWxGLWidget::sizeChanged(const SbVec2s & size){
    (void) size; // used only in debug builds
#if SOWX_DEBUG
    SoDebugError::postInfo("SoWxGLWidget::sizeChanged",
                           "<%d, %d>",
                           size[0], size[1]
    );
#endif
    // Do nothing
}

// Invoked when the GL area is replaced (buildGLWidget()), for the
// subclasses: SoWxRenderArea reinitializes its scene managers. The GL
// widget itself has nothing to update.
void
SoWxGLWidget::widgetChanged(wxWindow* /*w*/){
}

#undef PRIVATE
#undef PUBLIC
