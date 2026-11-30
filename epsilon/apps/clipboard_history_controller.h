#pragma once

#include <escher/clipboard.h>
#include <escher/menu_cell.h>
#include <escher/pointer_text_view.h>
#include <escher/selectable_list_view_controller.h>

class ClipboardHistoryController
    : public Escher::SelectableListViewController<
          Escher::StandardMemoizedListViewDataSource> {
 public:
  ClipboardHistoryController();
  void open();
  bool handleEvent(Ion::Events::Event event) override;
  int numberOfRows() const override;
  Escher::HighlightCell* reusableCell(int index, int type) override;
  int reusableCellCount(int type) const override;
  void fillCellForRow(Escher::HighlightCell* cell, int row) override;
  bool canSelectCellAtRow(int row) override;
  KDCoordinate nonMemoizedRowHeight(int row) override;

 private:
  constexpr static int k_numberOfCells =
      Escher::Clipboard::k_maxNumberOfHistoryItems + 1;
  using HistoryCell = Escher::MenuCell<Escher::PointerTextView>;
  HistoryCell m_cells[k_numberOfCells];
};
