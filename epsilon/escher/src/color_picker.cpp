#include <apps/global_preferences.h>
#include <escher/layout_preferences.h>
#include <escher/palette.h>
#include <escher/theme/color_picker.h>
#include <escher/theme/dark_theme.h>
#include <escher/theme/light_theme.h>
#include <omg/unreachable.h>

namespace Escher {

KDColor ColorPicker::ResolveCustomColor(KDColor color) {
  switch (GetCurrentTheme()) {
    case Theme::Light:
      return color;
    case Theme::Dark:
      return Palette::Black;
    default:
      OMG_UNREACHABLE
  }
}

KDColor ColorPicker::ResolveCustomColorForHighlight(KDColor color) {
  switch (GetCurrentTheme()) {
    case Theme::Light:
      return color;
    case Theme::Dark:
      return Palette::DARK_VioletDeep;
    default:
      OMG_UNREACHABLE
  }
}

KDColor ColorPicker::ResolveCustomColorForText(KDColor color) {
  switch (GetCurrentTheme()) {
    case Theme::Light:
      return color;
    case Theme::Dark:
      return Palette::DARK_VioletPale;
    default:
      OMG_UNREACHABLE
  }
}

ColorPicker::BlendLevel ColorPicker::GetBlendLevel() {
  switch (GetCurrentTheme()) {
    case Theme::Light:
      return BlendLevel::High;
    case Theme::Dark:
      return BlendLevel::Low;
    default:
      OMG_UNREACHABLE
  }
}

ColorPicker::SelectionThickness ColorPicker::GetSelectionThickness() {
  switch (GetCurrentTheme()) {
    case Theme::Light:
      return SelectionThickness::Simple;
    case Theme::Dark:
      return SelectionThickness::Double;
    default:
      OMG_UNREACHABLE
  }
}

bool ColorPicker::HasTableGrid() {
  switch (GetCurrentTheme()) {
    case Theme::Light:
      return false;
    case Theme::Dark:
      return true;
    default:
      OMG_UNREACHABLE
  }
}

Theme ColorPicker::GetCurrentTheme() { return SharedPreferences->theme(); }

KDColor ColorPicker::Get(Theme theme, ThemeComponent component) {
  KDColor accent = KDColor::RGB24(SharedGlobalPrefs().accentColor());
  uint32_t luminance = 299 * accent.red() + 587 * accent.green() +
                       114 * accent.blue();
  KDColor accentText = luminance >= 128000 ? Palette::Black : Palette::White;
  switch (component) {
    case ThemeComponent::ActiveTabSelected:
    case ThemeComponent::InactiveTabSelected:
    case ThemeComponent::SurfaceSelect:
    case ThemeComponent::SurfaceSelectApps:
    case ThemeComponent::SwitchButtonActive:
    case ThemeComponent::ToggleDotActive:
    case ThemeComponent::Curve:
    case ThemeComponent::TokenMainColor:
    case ThemeComponent::TokenBatteryLevel:
    case ThemeComponent::BorderPurple:
    case ThemeComponent::TextPurple:
      return accent;
    case ThemeComponent::TextSelect:
    case ThemeComponent::TextSelectPurple:
      return accentText;
    default:
      break;
  }
  switch (theme) {
    case Theme::Light:
      return k_lightTheme.get(component);
    case Theme::Dark:
      return k_darkTheme.get(component);
    default:
      OMG_UNREACHABLE
  }
}

}  // namespace Escher
