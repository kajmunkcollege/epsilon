#include "appearance_controller.h"

#include <apps/apps_container.h>
#include <apps/global_preferences.h>
#include <apps/i18n.h>
#include <assert.h>
#include <string.h>

using namespace Escher;

namespace Settings {
namespace {

int hexDigit(char c) {
  if (c >= '0' && c <= '9') {
    return c - '0';
  }
  if (c >= 'A' && c <= 'F') {
    return c - 'A' + 10;
  }
  if (c >= 'a' && c <= 'f') {
    return c - 'a' + 10;
  }
  return -1;
}

bool parseHexColor(const char* text, uint32_t* color) {
  if (text[0] == '#') {
    text++;
  }
  if (strlen(text) != 6) {
    return false;
  }
  uint32_t result = 0;
  for (int i = 0; i < 6; i++) {
    int digit = hexDigit(text[i]);
    if (digit < 0) {
      return false;
    }
    result = (result << 4) | digit;
  }
  *color = result;
  return true;
}

void formatHexColor(char* buffer, uint32_t color) {
  constexpr char k_hexDigits[] = "0123456789ABCDEF";
  for (int i = 0; i < 6; i++) {
    buffer[i] = k_hexDigits[(color >> (20 - 4 * i)) & 0xF];
  }
  buffer[6] = 0;
}

}  // namespace

AppearanceController::AppearanceController(Responder* parentResponder)
    : GenericSubController(parentResponder),
      m_accentCell(&m_selectableListView, this) {
  m_accentCell.accessory()->setFillAvailableWidth(false);
  m_accentCell.accessory()->setMinimalWidth(
      7 * KDFont::GlyphWidth(KDFont::Size::Large) + TextCursorView::k_width);
}

const char* AppearanceController::title() const {
  return I18n::translate(I18n::Message::Appearance);
}

bool AppearanceController::handleEvent(Ion::Events::Event event) {
  if (selectedRow() == k_darkModeRow) {
    AbstractMenuCell* cell =
        static_cast<AbstractMenuCell*>(m_selectableListView.cell(k_darkModeRow));
    if (cell->canBeActivatedByEvent(event)) {
      GlobalPreferences* preferences =
          GlobalPreferences::SharedGlobalPreferences();
      preferences->setTheme(preferences->theme() == Theme::Dark ? Theme::Light
                                                                : Theme::Dark);
      AppsContainer::sharedAppsContainer()->redrawWindow(true);
      m_selectableListView.reloadSelectedCell();
      return true;
    }
  }
  return GenericSubController::handleEvent(event);
}

int AppearanceController::typeAtRow(int row) const {
  assert(row >= 0 && row < k_numberOfRows);
  return row == k_darkModeRow ? k_switchCellType : k_accentCellType;
}

HighlightCell* AppearanceController::reusableCell(int index, int type) {
  assert(index == 0);
  if (type == k_switchCellType) {
    return &m_darkModeCell;
  }
  assert(type == k_accentCellType);
  return &m_accentCell;
}

int AppearanceController::reusableCellCount(int type) const {
  assert(type == k_switchCellType || type == k_accentCellType);
  return 1;
}

void AppearanceController::fillCellForRow(HighlightCell* cell, int row) {
  if (row == k_darkModeRow) {
    SwitchCell* switchCell = static_cast<SwitchCell*>(cell);
    switchCell->label()->setMessage(I18n::Message::DarkMode);
    switchCell->accessory()->setState(SharedGlobalPrefs().theme() ==
                                      Theme::Dark);
    return;
  }

  assert(row == k_accentColorRow);
  AccentCell* accentCell = static_cast<AccentCell*>(cell);
  accentCell->label()->setMessage(I18n::Message::AccentColor);
  char colorText[7];
  formatHexColor(colorText, SharedGlobalPrefs().accentColor());
  accentCell->textField()->setText(colorText);
}

KDCoordinate AppearanceController::nonMemoizedRowHeight(int row) {
  if (row == k_darkModeRow) {
    SwitchCell tempCell;
    return protectedNonMemoizedRowHeight(&tempCell, row);
  }
  AccentCell tempCell;
  return protectedNonMemoizedRowHeight(&tempCell, row);
}

bool AppearanceController::textFieldDidFinishEditing(
    AbstractTextField* textField, Ion::Events::Event) {
  if (textField != m_accentCell.textField()) {
    return false;
  }

  uint32_t color;
  if (!parseHexColor(textField->draftText(), &color)) {
    return false;
  }

  GlobalPreferences::SharedGlobalPreferences()->setAccentColor(color);
  char normalizedColor[7];
  formatHexColor(normalizedColor, color);
  textField->setText(normalizedColor);
  AppsContainer::sharedAppsContainer()->redrawWindow(true);
  return true;
}

}  // namespace Settings
