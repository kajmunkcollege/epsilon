#pragma once

#include <escher/cell_widget.h>
#include <escher/view.h>

namespace Escher {

class GaugeView : public View, public CellWidget {
 public:
  GaugeView() = default;
  ~GaugeView();
  float level() const { return m_level; }
  void setLevel(float level);
  static void setAnimationsEnabled(bool enabled);
  static bool animationIsActive();
  static bool animate();
  constexpr static int k_animationFrameCount = 5;
  void drawRect(KDContext* ctx, KDRect rect) const override;
  KDSize minimalSizeForOptimalDisplay() const override;
  constexpr static KDCoordinate k_indicatorDiameter = 10;

  static int DirectionForEvent(Ion::Events::Event event) {
    return event == Ion::Events::Right || event == Ion::Events::Plus
               ? 1
               : (event == Ion::Events::Left || event == Ion::Events::Minus
                      ? -1
                      : 0);
  }

  // CellWidget
  const View* view() const override { return this; }
  void setHighlighted(bool highlighted) override;
  bool canBeActivatedByEvent(Ion::Events::Event event) const override {
    return DirectionForEvent(event) != 0;
  }

 private:
  constexpr static KDCoordinate k_thickness = 2;
  float m_level = 1.0;
  float m_targetLevel = 1.0;
  float m_animationStartLevel = 1.0;
  bool m_hasBeenInitialized = false;
  bool m_isHighlighted = false;
  static bool s_animationsEnabled;
  static GaugeView* s_animatingGauge;
  static int s_animationFrame;
};

}  // namespace Escher
