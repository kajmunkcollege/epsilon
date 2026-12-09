#include "title_bar_view.h"

#include <escher/theme/color_picker.h>
#include <exam_icon.h>
#include <omg/unreachable.h>
#include <poincare/print.h>

#include <array>

#include "exam_mode_manager.h"
#include "global_preferences.h"

extern "C" {
#include <assert.h>
}

using namespace Poincare;
using namespace Escher;

/* Typical LiPo open-circuit voltage curve from Maxim/ADI Application Note 4189.
 * The values are per cell, at room temperature after a 60-minute rest. */
struct BatteryPercentPoint {
  int millivolts;
  int percent;
};

constexpr static BatteryPercentPoint k_batteryPercentCurve[] = {
    {3306, 0},  {3675, 5},  {3687, 10}, {3710, 15}, {3741, 20},
    {3762, 25}, {3775, 30}, {3784, 35}, {3793, 40}, {3806, 45},
    {3821, 50}, {3841, 55}, {3884, 60}, {3918, 65}, {3945, 70},
    {3975, 75}, {4008, 80}, {4045, 85}, {4086, 90}, {4129, 95},
    {4177, 100},
};

TitleBarView::TitleBarView()
    : View(),
      m_titleView(I18n::Message::Default, k_glyphsFormat),
      m_preferenceView(k_glyphsFormat),
      m_examModeIconView(*ImageStore::ExamIcon),
      m_examModeTextView(I18n::Message::Default, k_glyphsFormat),
      m_batteryPercentView(k_glyphsFormat) {
  m_preferenceView.setAlignment(KDGlyph::k_alignRight, KDGlyph::k_alignCenter);
  m_batteryPercentView.setAlignment(KDGlyph::k_alignRight,
                                    KDGlyph::k_alignCenter);
}

void TitleBarView::drawRect(KDContext* ctx, KDRect rect) const {
  /* As we cheated to layout the title view, we have to fill a very thin
   * rectangle at the top with the background color. */
  ctx->fillRect(KDRect(0, 0, bounds().width(), k_verticalShift),
                ColorPicker::Resolve(k_backgroundColor));
}

void TitleBarView::setTitle(I18n::Message title) {
  m_titleView.setMessage(title);
}

bool TitleBarView::setChargeState(Ion::Battery::Charge chargeState) {
  bool iconChanged = m_batteryView.setChargeState(chargeState);
  bool percentChanged = refreshBatteryPercent(chargeState);
  return iconChanged || percentChanged;
}

bool TitleBarView::refreshBatteryPercent(Ion::Battery::Charge chargeState) {
  /* Voltage changes with load and immediately after USB is unplugged. Smooth
   * the measurement so those short transients do not become percentage jumps.
   * Charging voltage is allowed to rise a little faster than discharging
   * voltage is allowed to fall. */
  float measuredVoltage = Ion::Battery::voltage();
  bool isCharging = Ion::Battery::isCharging();
  if (!m_batteryVoltageInitialized) {
    m_filteredBatteryVoltage = measuredVoltage;
    m_batteryVoltageInitialized = true;
  } else {
    float smoothing = isCharging ? 0.20f : 0.10f;
    m_filteredBatteryVoltage +=
        smoothing * (measuredVoltage - m_filteredBatteryVoltage);
  }

  /* Convert the filtered voltage using linear interpolation between the
   * measured points of the LiPo curve. */
  int millivolts =
      static_cast<int>(m_filteredBatteryVoltage * 1000.0f + 0.5f);
  constexpr size_t curvePointCount =
      sizeof(k_batteryPercentCurve) / sizeof(k_batteryPercentCurve[0]);
  float percent;
  if (millivolts <= k_batteryPercentCurve[0].millivolts) {
    percent = k_batteryPercentCurve[0].percent;
  } else if (millivolts >=
             k_batteryPercentCurve[curvePointCount - 1].millivolts) {
    percent = k_batteryPercentCurve[curvePointCount - 1].percent;
  } else {
    percent = 100.0f;
    for (size_t i = 1; i < curvePointCount; i++) {
      const BatteryPercentPoint &lower = k_batteryPercentCurve[i - 1];
      const BatteryPercentPoint &upper = k_batteryPercentCurve[i];
      if (millivolts <= upper.millivolts) {
        float voltageFraction =
            static_cast<float>(millivolts - lower.millivolts) /
            static_cast<float>(upper.millivolts - lower.millivolts);
        percent =
            lower.percent +
            voltageFraction * static_cast<float>(upper.percent - lower.percent);
        break;
      }
    }
  }

  /* Epsilon's built-in battery monitor is the authoritative low-battery
   * threshold. Never show more than 20% when it reports LOW, even if the
   * voltage-based estimate is higher. */
  if (chargeState == Ion::Battery::Charge::EMPTY) {
    percent = 0.0f;
  } else if (chargeState == Ion::Battery::Charge::LOW && percent > 20.0f) {
    percent = 20.0f;
  }

  int roundedPercent = static_cast<int>(percent + 0.5f);

  /* Ignore one-percent noise. A LOW transition is an exception: it must
   * immediately correct any displayed value above 20%. */
  bool forceLowCorrection =
      chargeState == Ion::Battery::Charge::LOW && m_batteryPercent > 20;
  if (roundedPercent == m_batteryPercent) {
    return false;
  }
  if (m_batteryPercent >= 0 && !forceLowCorrection) {
    int difference = roundedPercent - m_batteryPercent;
    if (difference > -2 && difference < 2) {
      return false;
    }
  }

  m_batteryPercent = roundedPercent;
  char buffer[k_batteryPercentTextSize];
  int length = 0;
  if (roundedPercent >= 100) {
    buffer[length++] = '1';
    buffer[length++] = '0';
    buffer[length++] = '0';
  } else {
    if (roundedPercent >= 10) {
      buffer[length++] = '0' + roundedPercent / 10;
    }
    buffer[length++] = '0' + roundedPercent % 10;
  }
  buffer[length++] = '%';
  buffer[length] = '\0';
  m_batteryPercentView.setText(buffer);
  return true;
}

bool TitleBarView::setIsCharging(bool isCharging) {
  return m_batteryView.setIsCharging(isCharging);
}

bool TitleBarView::setIsPlugged(bool isPlugged) {
  return m_batteryView.setIsPlugged(isPlugged);
}

bool TitleBarView::setShiftAlphaLockStatus(
    Ion::Events::ShiftAlphaStatus status) {
  return m_shiftAlphaLockView.setStatus(status);
}

void TitleBarView::updateBatteryAnimation() {
  m_batteryView.updateBatteryAnimation();
}

int TitleBarView::numberOfSubviews() const { return 8; }

View* TitleBarView::subviewAtIndex(int index) {
  View* views[] = {&m_titleView,          &m_preferenceView,
                   &m_examModeIconView,   &m_examModeTextView,
                   &m_shiftAlphaLockView, &m_batteryView,
                   &m_separatorView,      &m_batteryPercentView};
  assert(0 <= index && index < static_cast<int>(std::size(views)));
  return views[index];
}

void TitleBarView::layoutSubviews(bool force) {
  setChildFrame(&m_titleView,
                KDRect(0, k_verticalShift, bounds().width(),
                       bounds().height() - k_verticalShift),
                force);
  setChildFrame(&m_preferenceView,
                KDRect(Metric::TitleBarExternHorizontalMargin, 0,
                       m_preferenceView.minimalSizeForOptimalDisplay().width(),
                       bounds().height()),
                force);
  KDSize batterySize = m_batteryView.minimalSizeForOptimalDisplay();
  KDCoordinate batteryX = bounds().width() - batterySize.width() -
                          Metric::TitleBarExternHorizontalMargin;
  setChildFrame(
      &m_batteryView,
      KDRect(batteryX, (bounds().height() - batterySize.height()) / 2,
             batterySize),
      force);
  // The battery percentage is displayed on the left of the battery icon
  KDCoordinate percentX =
      batteryX - k_batteryPercentRightMargin - k_batteryPercentWidth;
  setChildFrame(&m_batteryPercentView,
                KDRect(percentX, k_batteryPercentVerticalShift,
                       k_batteryPercentWidth,
                       bounds().height() - k_batteryPercentVerticalShift),
                force);
  if (ExamModeManager::ExamMode().isActive()) {
    setChildFrame(
        &m_examModeIconView,
        KDRect(k_examIconMargin, (bounds().height() - k_examIconHeight) / 2,
               k_examIconWidth, k_examIconHeight),
        force);
    setChildFrame(&m_examModeTextView,
                  KDRect(k_examIconMargin - k_examTextWidth, k_verticalShift,
                         k_examTextWidth, bounds().height() - k_verticalShift),
                  force);
    I18n::Message examModeMessage;
    switch (ExamModeManager::ExamMode().ruleset()) {
      case ExamMode::Ruleset::English:
        examModeMessage = I18n::Message::ExamModeTitleBarUK;
        break;
      case ExamMode::Ruleset::Dutch:
        examModeMessage = I18n::Message::ExamModeTitleBarNL;
        break;
      case ExamMode::Ruleset::Portuguese:
        examModeMessage = I18n::Message::ExamModeTitleBarPT;
        break;
      case ExamMode::Ruleset::IBTest:
        examModeMessage = I18n::Message::ExamModeTitleBarIB;
        break;
      case ExamMode::Ruleset::STAAR:
        examModeMessage = I18n::Message::ExamModeTitleBarSTAAR;
        break;
      case ExamMode::Ruleset::Pennsylvania:
        examModeMessage = I18n::Message::ExamModeTitleBarPennsylvania;
        break;
      case ExamMode::Ruleset::SouthCarolina:
        examModeMessage = I18n::Message::ExamModeTitleBarSouthCarolina;
        break;
      case ExamMode::Ruleset::NorthCarolina:
        examModeMessage = I18n::Message::ExamModeTitleBarNorthCarolina;
        break;
      case ExamMode::Ruleset::SAT:
        examModeMessage = I18n::Message::ExamModeTitleBarSAT;
        break;
      default:
        examModeMessage = I18n::Message::Default;
    }
    m_examModeTextView.setMessage(examModeMessage);
  } else {
    setChildFrame(&m_examModeIconView, KDRectZero, force);
    m_examModeTextView.setMessage(I18n::Message::Default);
  }
  KDSize shiftAlphaLockSize =
      m_shiftAlphaLockView.minimalSizeForOptimalDisplay();
  setChildFrame(&m_shiftAlphaLockView,
                KDRect(percentX - k_alphaRightMargin - shiftAlphaLockSize.width(),
                       (bounds().height() - shiftAlphaLockSize.height()) / 2,
                       shiftAlphaLockSize),
                force);
  setChildFrame(&m_separatorView,
                KDRect(0, bounds().height() - Metric::CellSeparatorThickness,
                       bounds().width(), Metric::CellSeparatorThickness),
                force);
}

void TitleBarView::refreshPreferences() {
  char buffer[k_preferenceTextSize];
  // Display Sci/ or Eng/ if the print float mode is not decimal
  const Preferences::PrintFloatMode printFloatMode =
      SharedGlobalPrefs().displayMode();
  I18n::Message floatModeMessage =
      printFloatMode == Preferences::PrintFloatMode::Decimal
          ? I18n::Message::Default
          : (printFloatMode == Preferences::PrintFloatMode::Scientific
                 ? I18n::Message::Sci
                 : I18n::Message::Eng);
  // Display the angle unit
  const AngleUnit angleUnit = SharedGlobalPrefs().angleUnit();
  I18n::Message angleMessage;
  switch (angleUnit) {
    case AngleUnit::Degree:
      angleMessage = I18n::Message::Deg;
      break;
    case AngleUnit::None:
      OMG_UNREACHABLE;
      [[fallthrough]];
    case AngleUnit::Radian:
      angleMessage = I18n::Message::Rad;
      break;
    case AngleUnit::Gradian:
      angleMessage = I18n::Message::Gon;
      break;
  }
  Poincare::Print::CustomPrintf(buffer, k_preferenceTextSize, "%s%s",
                                I18n::translate(floatModeMessage),
                                I18n::translate(angleMessage));
  m_preferenceView.setText(buffer);
  // Layout the exam mode icon if needed
  layoutSubviews();
}

void TitleBarView::reload() {
  refreshPreferences();
  refreshBatteryPercent(Ion::Battery::level());
  markWholeFrameAsDirty();
}
