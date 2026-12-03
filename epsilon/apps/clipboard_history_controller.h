#pragma once

#include <escher/clipboard.h>
#include <escher/menu_cell.h>
#include <escher/layout_view.h>
#include <escher/selectable_list_view_controller.h>
#include <escher/stack_view_controller.h>
#include <ion/events.h>

class ClipboardHistoryController
    : public Escher::StackViewController::Custom<1> {
 public:
  ClipboardHistoryController();
  void open();

 private:
  class AnimatedSelectableListView : public Escher::SelectableListView {
   public:
    using Escher::SelectableListView::SelectableListView;
    bool handleEvent(Ion::Events::Event event) override;
  };

  class ListController
      : public Escher::SelectableListViewController<
            Escher::StandardMemoizedListViewDataSource,
            AnimatedSelectableListView> {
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
    using HistoryCell = Escher::MenuCell<Escher::LayoutView>;
    HistoryCell m_cells[k_numberOfCells];
  };

  ListController m_listController;
};
