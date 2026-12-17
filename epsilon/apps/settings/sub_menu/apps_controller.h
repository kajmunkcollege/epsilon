#pragma once

#include <stdint.h>

#include <escher/menu_cell.h>
#include <escher/message_text_view.h>
#include <escher/metric.h>
#include <escher/switch_view.h>

#include "generic_sub_controller.h"

namespace Settings {

class AppsController : public GenericSubController {
 public:
  explicit AppsController(Escher::Responder* parentResponder);
  const char* title() const override;
  int numberOfRows() const override;
  int typeAtRow(int row) const override;
  Escher::HighlightCell* reusableCell(int index, int type) override;
  int reusableCellCount(int type) const override;
  void fillCellForRow(Escher::HighlightCell* cell, int row) override;
  KDCoordinate nonMemoizedRowHeight(int row) override;
  bool handleEvent(Ion::Events::Event event) override;

 private:
  using SwitchCell =
      Escher::MenuCell<Escher::MessageTextView, Escher::EmptyCellWidget,
                       Escher::SwitchView>;
  using FixedCell =
      Escher::MenuCell<Escher::MessageTextView, Escher::MessageTextView>;
  using HelpCell = Escher::MenuCell<Escher::MessageTextView>;

  constexpr static int k_switchCellType = 0;
  constexpr static int k_fixedCellType = 1;
  constexpr static int k_helpCellType = 2;
  constexpr static int k_numberOfReusableSwitchCells =
      Escher::Metric::MinimalNumberOfScrollableRowsToFillDisplayHeight(
          Escher::AbstractMenuCell::k_minimalLargeFontCellHeight);

  int numberOfAppRows() const;
  bool hasValidCustomOrder() const;
  void fillCurrentOrder(uint8_t* order, int count) const;
  int snapshotIndexAtPosition(int position) const;
  void moveSelectedApp(int offset);

  SwitchCell m_switchCells[k_numberOfReusableSwitchCells];
  FixedCell m_settingsCell;
  HelpCell m_helpCell;
};

}  // namespace Settings
