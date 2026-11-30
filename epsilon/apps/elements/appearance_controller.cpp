#include "appearance_controller.h"

#include <apps/i18n.h>
#include <assert.h>

namespace Settings {

AppearanceController::AppearanceController(Escher::Responder* parentResponder)
    : Escher::ExplicitSelectableListViewController(parentResponder),
      // nullptr delegates: no validation yet, typing works but nothing is checked
      m_accentCell(&m_selectableListView, nullptr, nullptr),
      m_secondaryAccentCell(&m_selectableListView, nullptr, nullptr),
      m_darkModeCell(),
      m_darkModeEnabled(false) {
  m_accentCell.setMessage(I18n::Message::AccentColor);
  m_accentCell.textField()->setText("FFB734");  // placeholder hex

  m_secondaryAccentCell.setMessage(I18n::Message::SecondaryAccentColor);
  m_secondaryAccentCell.textField()->setText("FFCC7B");  // placeholder hex

  m_darkModeCell.setMessage(I18n::Message::DarkMode);
  m_darkModeCell.setState(m_darkModeEnabled);
}

const char* AppearanceController::title() const {
  return I18n::translate(I18n::Message::Appearance);
}

Escher::HighlightCell* AppearanceController::cell(int row) {
  assert(row >= 0 && row < k_numberOfRows);
  Escher::HighlightCell* cells[k_numberOfRows] = {
      &m_accentCell, &m_secondaryAccentCell, &m_darkModeCell};
  return cells[row];
}

bool AppearanceController::handleEvent(Ion::Events::Event event) {
  // Toggle the dark mode switch (placeholder: only flips the visual state)
  if (selectedRow() == k_darkModeRow &&
      (event == Ion::Events::OK || event == Ion::Events::EXE)) {
    m_darkModeEnabled = !m_darkModeEnabled;
    m_darkModeCell.setState(m_darkModeEnabled);
    return true;
  }
  return false;
}

}  // namespace Settings