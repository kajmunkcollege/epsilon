#ifndef SETTINGS_APPEARANCE_CONTROLLER_H
#define SETTINGS_APPEARANCE_CONTROLLER_H

#include <escher/explicit_selectable_list_view_controller.h>
#include <escher/message_table_cell_with_editable_text.h>
#include <escher/message_table_cell_with_switch.h>

namespace Settings {

// Sub page "Uiterlijk": accent colours (hex input) + dark mode switch.
// For now this only builds the UI elements, nothing is applied yet.
class AppearanceController : public Escher::ExplicitSelectableListViewController {
 public:
  AppearanceController(Escher::Responder* parentResponder);

  const char* title() const override;
  bool handleEvent(Ion::Events::Event event) override;

  int numberOfRows() const override { return k_numberOfRows; }
  Escher::HighlightCell* cell(int row) override;

 private:
  constexpr static int k_accentRow = 0;
  constexpr static int k_secondaryAccentRow = 1;
  constexpr static int k_darkModeRow = 2;
  constexpr static int k_numberOfRows = 3;

  Escher::MessageTableCellWithEditableText m_accentCell;
  Escher::MessageTableCellWithEditableText m_secondaryAccentCell;
  Escher::MessageTableCellWithSwitch m_darkModeCell;

  // Placeholder state, will be wired to Preferences later.
  bool m_darkModeEnabled;
};

}  // namespace Settings

#endif