#pragma once

#include <escher/clipboard.h>
#include <escher/menu_cell.h>
#include <escher/pointer_text_view.h>
#include <escher/selectable_list_view_controller.h>
#include <escher/stack_view_controller.h>

class ClipboardHistoryController
    : public Escher::StackViewController::Custom<1> {
 public:
  ClipboardHistoryController();
  void open();

 private:
  class ListController
      : public Escher::SelectableListViewController<
            Escher::StandardMemoizedListViewDataSource> {
   public:
    explicit ListController(Escher::Responder* parentResponder);
    const char* title() const override;
    void prepare();
    int numberOfRows() const override;
    Escher::HighlightCell* reusableCell(int index, int type) override;
    int reusableCellCount(int type) const override;
    void fillCellForRow(Escher::HighlightCell* cell, int row) override;
    bool canSelectCellAtRow(int row) override;
    KDCoordinate nonMemoizedRowHeight(int row) override;
    bool handleEvent(Ion::Events::Event event) override;

   private:
    constexpr static int k_numberOfCells =
        Escher::Clipboard::k_maxNumberOfHistoryItems;
    using HistoryCell = Escher::MenuCell<Escher::PointerTextView>;
    HistoryCell m_cells[k_numberOfCells];
  };

  ListController m_listController;
};
