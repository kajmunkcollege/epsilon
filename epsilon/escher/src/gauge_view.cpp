#include <escher/gauge_view.h>
#include <escher/menu_cell.h>
#include <escher/theme/color_picker.h>
#include <escher/theme/components.h>
#include <escher/theme/highlight.h>
#include <ion/events.h>

namespace Escher {

const uint8_t gaugeIndicatorMask
    [GaugeView::k_indicatorDiameter][GaugeView::k_indicatorDiameter] = {
        {0xFF, 0xFF, 0xE1, 0x0C, 0x00, 0x00, 0x0C, 0xE1, 0xFF, 0xFF},
        {0xFF, 0x45, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x45, 0xFF},
        {0xE1, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xE1},
        {0x0C, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0C},
        {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
        {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
        {0x0C, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0C},
        {0xE1, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xE1},
        {0xFF, 0x45, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x45, 0xFF},
        {0xFF, 0xFF, 0xE1, 0x0C, 0x00, 0x00, 0x0C, 0xE1, 0xFF, 0xFF},
};

bool GaugeView::s_animationsEnabled = false;
GaugeView* GaugeView::s_animatingGauge = nullptr;
int GaugeView::s_animationFrame = 0;

GaugeView::~GaugeView() {
  if (s_animatingGauge == this) {
    s_animatingGauge = nullptr;
    s_animationFrame = 0;
  }
}

void GaugeView::setAnimationsEnabled(bool enabled) {
  s_animationsEnabled = enabled;
  if (!enabled && s_animatingGauge) {
    GaugeView* view = s_animatingGauge;
    s_animatingGauge = nullptr;
    s_animationFrame = 0;
    view->m_level = view->m_targetLevel;
    view->markWholeFrameAsDirty();
  }
}

bool GaugeView::animationIsActive() { return s_animatingGauge != nullptr; }

bool GaugeView::animate() {
  GaugeView* view = s_animatingGauge;
  if (!view) {
    return false;
  }
  s_animationFrame++;
  float progress =
      static_cast<float>(s_animationFrame) / k_animationFrameCount;
  float inverse = 1.f - progress;
  float easedProgress = 1.f - inverse * inverse * inverse;
  view->m_level = view->m_animationStartLevel +
                  (view->m_targetLevel - view->m_animationStartLevel) *
                      easedProgress;
  if (s_animationFrame >= k_animationFrameCount) {
    view->m_level = view->m_targetLevel;
    s_animatingGauge = nullptr;
    s_animationFrame = 0;
  }
  view->markWholeFrameAsDirty();
  return true;
}

void GaugeView::setLevel(float level) {
  level = level < 0 ? 0 : level;
  level = level > 1 ? 1 : level;
  if (!m_hasBeenInitialized) {
    m_level = m_targetLevel = level;
    m_hasBeenInitialized = true;
    markWholeFrameAsDirty();
    return;
  }
  if (m_targetLevel == level) {
    return;
  }

  if (s_animatingGauge && s_animatingGauge != this) {
    s_animatingGauge->m_level = s_animatingGauge->m_targetLevel;
    s_animatingGauge->markWholeFrameAsDirty();
    s_animatingGauge = nullptr;
    s_animationFrame = 0;
  }

  m_targetLevel = level;
  if (!s_animationsEnabled || Ion::Events::isRepeating()) {
    if (s_animatingGauge == this) {
      s_animatingGauge = nullptr;
      s_animationFrame = 0;
    }
    m_level = level;
    markWholeFrameAsDirty();
    return;
  }

  m_animationStartLevel = m_level;
  s_animatingGauge = this;
  s_animationFrame = 0;
}

void GaugeView::setHighlighted(bool highlighted) {
  if (m_isHighlighted != highlighted) {
    m_isHighlighted = highlighted;
    markWholeFrameAsDirty();
  }
}

void GaugeView::drawRect(KDContext* ctx, KDRect rect) const {
  ctx->fillRect(bounds(), ColorPicker::Resolve(
                              Highlight(k_defaultBackground, m_isHighlighted)));
  /* Draw the gauge centered vertically on all the width available */
  KDCoordinate width = bounds().width() - k_indicatorDiameter;
  KDCoordinate height = bounds().height();
  KDColor gaugeIndicatorWorkingBuffer[GaugeView::k_indicatorDiameter *
                                      GaugeView::k_indicatorDiameter];

  ctx->fillRect(KDRect(k_indicatorDiameter / 2, (height - k_thickness) / 2,
                       width * m_level, k_thickness),
                ColorPicker::Resolve(Highlight(ThemeComponent::TokenMainColor,
                                               m_isHighlighted)));
  ctx->fillRect(
      KDRect(k_indicatorDiameter / 2 + width * m_level,
             (height - k_thickness) / 2, width * (1.0f - m_level), k_thickness),
      ColorPicker::Resolve(
          Highlight(ThemeComponent::TokenInactive, m_isHighlighted)));
  KDRect frame(width * m_level, (height - k_indicatorDiameter) / 2,
               k_indicatorDiameter, k_indicatorDiameter);
  ctx->blendRectWithMask(
      frame, ColorPicker::Resolve(ThemeComponent::TokenMainColor),
      (const uint8_t*)gaugeIndicatorMask, gaugeIndicatorWorkingBuffer);
}

KDSize GaugeView::minimalSizeForOptimalDisplay() const {
  return KDSize(12 * k_indicatorDiameter, k_indicatorDiameter);
}

}  // namespace Escher
