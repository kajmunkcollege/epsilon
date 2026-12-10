#pragma once

#include <escher/container.h>
#include <escher/selectable_list_view.h>

#include "history_view_cell.h"

namespace Calculation {

class CalculationSelectableListView : public Escher::SelectableListView {
 public:
  CalculationSelectableListView(
      Escher::Responder* parentResponder,
      Escher::ListViewDataSource* dataSource,
      Escher::SelectableListViewDataSource* selectionDataSource,
      Escher::SelectableListViewDelegate* delegate = nullptr);
  bool isScrolledToBottom() const;
  void didChangeSelectionAndDidScroll(bool keepBottom = false);
  void scrollToSubviewOfTypeOfCellAtRow(
      HistoryViewCellDataSource::SubviewType subviewType, int row);

 protected:
  // Calculation history has variable-height cells. Keep its original viewport
  // behavior instead of reserving space for adjacent history rows.
  bool keepAdjacentRowsVisible() const override { return false; }
  // The variable-height calculation history must retain Epsilon's original
  // immediate scrolling behavior. Animating its viewport makes recycled
  // calculation rows appear to jump while selection changes.
  bool shouldAnimateScrolling() const override { return false; }
  void handleResponderChainEvent(ResponderChainEvent event) override;
};

}  // namespace Calculation
