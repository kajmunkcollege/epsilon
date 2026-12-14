#pragma once

#include <apps/i18n.h>
#include <escher/list_view_data_source.h>
#include <escher/menu_cell.h>
#include <escher/message_text_view.h>
#include <escher/selectable_list_view.h>
#include <escher/selectable_list_view_data_source.h>
#include <escher/selectable_list_view_delegate.h>
#include <escher/view_controller.h>

namespace Calculation {

class ExpressionsListController;

class AdditionalResultsMenuController
    : public Escher::ViewController,
      public Escher::StandardMemoizedListViewDataSource,
      public Escher::SelectableListViewDataSource,
      public Escher::SelectableListViewDelegate {
 public:
  AdditionalResultsMenuController();
  void setOptions(ExpressionsListController* additionalResults,
                  double conversionValue, const char* conversionUnit);

  Escher::View* view() override { return &m_selectableListView; }
  const char* title() const override;
  bool handleEvent(Ion::Events::Event event) override;
  int numberOfRows() const override;
  Escher::HighlightCell* reusableCell(int index, int type) override;
  int reusableCellCount(int type) const override;
  void fillCellForRow(Escher::HighlightCell* cell, int row) override;
  KDCoordinate nonMemoizedRowHeight(int row) override;

 protected:
  void handleResponderChainEvent(ResponderChainEvent event) override;

 private:
  void openConverter();

  Escher::SelectableListView m_selectableListView;
  Escher::MenuCell<Escher::MessageTextView> m_cells[2];
  ExpressionsListController* m_additionalResults;
  double m_conversionValue;
  char m_conversionUnit[16];
};

}  // namespace Calculation
