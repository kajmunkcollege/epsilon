#pragma once

#include <escher/menu_cell.h>
#include <escher/menu_cell_with_editable_text.h>
#include <escher/message_text_view.h>
#include <escher/switch_view.h>
#include <escher/text_field_delegate.h>

#include "generic_sub_controller.h"

namespace Settings {

class AppearanceController : public GenericSubController,
                             public Escher::TextFieldDelegate {
 public:
  AppearanceController(Escher::Responder* parentResponder);
  const char* title() const override;
  bool textFieldDidFinishEditing(Escher::AbstractTextField* textField,
                                 Ion::Events::Event event) override;
  bool handleEvent(Ion::Events::Event event) override;
  int numberOfRows() const override { return k_numberOfRows; }
  int typeAtRow(int row) const override;
  Escher::HighlightCell* reusableCell(int index, int type) override;
  int reusableCellCount(int type) const override;
  void fillCellForRow(Escher::HighlightCell* cell, int row) override;
  KDCoordinate nonMemoizedRowHeight(int row) override;

 private:
  constexpr static int k_darkModeRow = 0;
  constexpr static int k_animationsRow = 1;
  constexpr static int k_accentColorRow = 2;
  constexpr static int k_numberOfRows = 3;

  constexpr static int k_switchCellType = 0;
  constexpr static int k_accentCellType = 1;

  using SwitchCell =
      Escher::MenuCell<Escher::MessageTextView, Escher::EmptyCellWidget,
                       Escher::SwitchView>;
  using AccentCell = Escher::MenuCellWithEditableText<Escher::MessageTextView>;

  SwitchCell m_switchCells[2];
  AccentCell m_accentCell;
};

}  // namespace Settings
