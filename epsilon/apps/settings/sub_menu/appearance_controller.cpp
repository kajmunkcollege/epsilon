#include "appearance_controller.h"

#include <apps/i18n.h>
#include <assert.h>

using namespace Escher;

namespace Settings {

AppearanceController::AppearanceController(Responder* parentResponder)
    : GenericSubController(parentResponder), m_darkModeEnabled(false) {}

const char* AppearanceController::title() const {
  return I18n::translate(I18n::Message::Appearance);
}

bool AppearanceController::handleEvent(Ion::Events::Event event) {
  if (selectedRow() == k_darkModeRow &&
      (event == Ion::Events::OK || event == Ion::Events::EXE)) {
    // Placeholder: only flips the visual state
    m_darkModeEnabled = !m_darkModeEnabled;
    m_selectableListView.reloadCell(k_darkModeRow);
    return true;
  }
  return GenericSubController::handleEvent(event);
}

int AppearanceController::typeAtRow(int row) const {
  return row == k_darkModeRow ? k_switchCellType : k_colorCellType;
}

HighlightCell* AppearanceController::reusableCell(int index, int type) {
  if (type == k_switchCellType) {
    assert(index == 0);
    return &m_darkModeCell;
  }
  assert(type == k_colorCellType);
  assert(index >= 0 && index < k_numberOfColorCells);
  return &m_colorCells[index];
}

int AppearanceController::reusableCellCount(int type) const {
  return type == k_switchCellType ? 1 : k_numberOfColorCells;
}

void AppearanceController::fillCellForRow(HighlightCell* cell, int row) {
  // Do not call GenericSubController::fillCellForRow: it needs a message tree
  if (row == k_darkModeRow) {
    SwitchCell* switchCell = static_cast<SwitchCell*>(cell);
    switchCell->label()->setMessage(I18n::Message::DarkMode);
    switchCell->accessory()->setState(m_darkModeEnabled);
    return;
  }
  ColorCell* colorCell = static_cast<ColorCell*>(cell);
  bool isAccent = (row == k_accentRow);
  colorCell->label()->setMessage(isAccent ? I18n::Message::AccentColor
                                          : I18n::Message::SecondaryAccentColor);
  colorCell->subLabel()->setText(isAccent ? "#FFB734" : "#FFCC7B");
}

KDCoordinate AppearanceController::nonMemoizedRowHeight(int row) {
  if (row == k_darkModeRow) {
    SwitchCell tempCell;
    return protectedNonMemoizedRowHeight(&tempCell, row);
  }
  ColorCell tempCell;
  return protectedNonMemoizedRowHeight(&tempCell, row);
}

}  // namespace Settings