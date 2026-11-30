#pragma once

#include <escher/menu_cell.h>
#include <escher/message_text_view.h>
#include <escher/switch_view.h>

#include "generic_sub_controller.h"

namespace Settings {

// Sub page "Uiterlijk": accent colours (hex) + dark mode switch.
// Placeholder UI only: nothing is applied or stored yet.
class AppearanceController : public GenericSubController {
 public:
  AppearanceController(Escher::Responder* parentResponder);
  const char* title() const override;
  bool handleEvent(Ion::Events::Event event) override;
  int numberOfRows() const override { return k_numberOfRows; }
  int typeAtRow(int row) const override;
  Escher::HighlightCell* reusableCell(int index, int type) override;
  int reusableCellCount(int type) const override;
  void fillCellForRow(Escher::HighlightCell* cell, int row) override;
  KDCoordinate nonMemoizedRowHeight(int row) override;

 private:
  constexpr static int k_accentRow = 0;
  constexpr static int k_secondaryAccentRow = 1;
  constexpr static int k_darkModeRow = 2;
  constexpr static int k_numberOfRows = 3;
  constexpr static int k_numberOfColorCells = 2;

  constexpr static int k_colorCellType = 0;
  constexpr static int k_switchCellType = 1;

  using ColorCell =
      Escher::MenuCell<Escher::MessageTextView, Escher::MessageTextView>;
  using SwitchCell =
      Escher::MenuCell<Escher::MessageTextView, Escher::EmptyCellWidget,
                       Escher::SwitchView>;

  ColorCell m_colorCells[k_numberOfColorCells];
  SwitchCell m_darkModeCell;
  bool m_darkModeEnabled;
};

}  // namespace Settings