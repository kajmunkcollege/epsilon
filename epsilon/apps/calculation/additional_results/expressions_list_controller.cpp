#include "expressions_list_controller.h"

#include <apps/apps_container.h>
#include <apps/converter/app.h>
#include <poincare/helpers/expression_equal_sign.h>
#include <poincare/src/expression/projection.h>

#include "../app.h"
#include "../edit_expression_controller.h"

using namespace Poincare;
using namespace Escher;
using namespace Shared;

namespace Calculation {

/* Inner List Controller */

ExpressionsListController::InnerListController::InnerListController(
    ExpressionsListController* dataSource, SelectableListViewDelegate* delegate)
    : ViewController(dataSource),
      m_selectableListView(this, dataSource, dataSource, delegate) {
  m_selectableListView.resetMargins();
  m_selectableListView.hideScrollBars();
}

void ExpressionsListController::InnerListController::handleResponderChainEvent(
    Responder::ResponderChainEvent event) {
  if (event.type == ResponderChainEventType::HasBecomeFirst) {
    m_selectableListView.reloadData();
  } else {
    ViewController::handleResponderChainEvent(event);
  }
}

/* List Controller */

ExpressionsListController::ExpressionsListController(
    EditExpressionController* editExpressionController,
    bool highlightWholeCells, SelectableListViewDelegate* delegate)
    : StackViewController::Default(nullptr, &m_listController,
                                   StackViewController::Style::PurpleWhite),
      m_listController(this, delegate),
      m_editExpressionController(editExpressionController) {
  for (int i = 0; i < k_maxNumberOfRows; i++) {
    m_cells[i].label()->setParentResponder(
        m_listController.selectableListView());
    m_cells[i].setHighlightWholeCell(highlightWholeCells);
  }
}

void ExpressionsListController::setConvertValue(double value,
                                                const char* unitSymbol) {
  m_convertValue = value;
  int i = 0;
  if (unitSymbol) {
    while (i < static_cast<int>(sizeof(m_convertUnit)) - 1 &&
           unitSymbol[i]) {
      m_convertUnit[i] = unitSymbol[i];
      i++;
    }
  }
  m_convertUnit[i] = '\0';
  m_hasConvertAction = true;
  // The list is reloaded when its inner controller becomes first responder.
  // Do not reload it here: it is still hidden and may steal focus from the
  // currently displayed controller.
  m_listController.selectableListView()->resetSizeAndOffsetMemoization();
}

bool ExpressionsListController::handleEvent(Ion::Events::Event event) {
  if (isConvertRow(selectedRow())) {
    if (event == Ion::Events::OK || event == Ion::Events::EXE ||
        event == Ion::Events::Right) {
      openConverter();
      return true;
    }
    return false;
  }
  if (event == Ion::Events::OK || event == Ion::Events::EXE) {
    assert(selectedRow() >= 0);
    HighlightCell* cell =
        m_listController.selectableListView()->cell(selectedRow());
    Layout layout = layoutAtIndex(cell, selectedRow());
    App::app()->modalViewController()->dismissModal();
    m_editExpressionController->insertLayout(layout);
    return true;
  }
  return false;
}

void ExpressionsListController::handleResponderChainEvent(
    Responder::ResponderChainEvent event) {
  if (event.type == ResponderChainEventType::HasBecomeFirst) {
    selectRow(0);
    m_listController.selectableListView()->resetSizeAndOffsetMemoization();
    App::app()->setFirstResponder(&m_listController);
    // Additional outputs should have at least one row to display
    assert(numberOfRows() > 0);
  } else {
    Escher::StackViewController::Default::handleResponderChainEvent(event);
  }
}

void ExpressionsListController::viewDidDisappear() {
  tidy();
  StackViewController::viewDidDisappear();
}

void ExpressionsListController::tidy() {
  m_hasConvertAction = false;
  m_convertValue = 0.0;
  // Reset layout and cell memoization to avoid taking extra space in the pool
  m_listController.selectableListView()->resetSizeAndOffsetMemoization();
  for (int i = 0; i < k_maxNumberOfRows; i++) {
    m_cells[i].label()->resetLayouts();
    /* By reseting m_layouts, numberOfRow will go down to 0, and the highlighted
     * cells won't be unselected. Therefore we unselect them here. */
    m_cells[i].setHighlighted(false);
    m_layouts[i] = Layout();
    m_exactLayouts[i] = Layout();
    m_approximatedLayouts[i] = Layout();
    m_isStrictlyEqual[i] = false;
  }
}

int ExpressionsListController::typeAtRow(int row) const {
  return isConvertRow(row) ? k_convertCellType : k_expressionCellType;
}

int ExpressionsListController::reusableCellCount(int type) const {
  if (type == k_convertCellType) {
    return m_hasConvertAction ? 1 : 0;
  }
  return type == k_expressionCellType ? k_maxNumberOfRows : 0;
}

HighlightCell* ExpressionsListController::reusableCell(int index, int type) {
  if (type == k_convertCellType) {
    assert(index == 0);
    return &m_convertCell;
  }
  assert(type == k_expressionCellType);
  return &m_cells[index];
}

KDCoordinate ExpressionsListController::convertRowHeight() {
  // Do not call protectedNonMemoizedRowHeight here: it dispatches
  // fillCellForRow virtually, where row 0 is an expression cell.
  m_convertCell.initSize(m_width);
  fillConvertCell(&m_convertCell);
  return m_convertCell.minimalSizeForOptimalDisplay().height();
}

void ExpressionsListController::fillConvertCell(HighlightCell* cell) {
  static_cast<
      MenuCell<MessageTextView, EmptyCellWidget, ChevronView>*>(cell)
      ->label()->setMessage(I18n::Message::Convert);
}

KDCoordinate ExpressionsListController::nonMemoizedRowHeight(int row) {
  if (isConvertRow(row)) {
    return convertRowHeight();
  }
  AdditionalResultCell tempCell;
  return protectedNonMemoizedRowHeight(&tempCell, row);
}

void ExpressionsListController::fillCellForRow(HighlightCell* cell, int row) {
  if (isConvertRow(row)) {
    return fillConvertCell(cell);
  }
  /* Note : To further optimize memoization space in the pool, layout
   * serialization could be memoized instead, and layout would be recomputed
   * here, when setting cell's layout. */
  AdditionalResultCell* myCell = static_cast<AdditionalResultCell*>(cell);
  myCell->label()->setLayouts(m_layouts[row], m_exactLayouts[row],
                              m_approximatedLayouts[row]);
  myCell->subLabel()->setMessage(messageAtIndex(row));
  myCell->label()->setComparisonSign(m_isStrictlyEqual[row], true);
}

int ExpressionsListController::numberOfExpressionRows() const {
  int nbOfRows = 0;
  for (size_t i = 0; i < k_maxNumberOfRows; i++) {
    if (!m_layouts[i].isUninitialized() ||
        !m_exactLayouts[i].isUninitialized() ||
        !m_approximatedLayouts[i].isUninitialized()) {
      nbOfRows++;
    }
  }
  return nbOfRows;
}

int ExpressionsListController::numberOfRows() const {
  return numberOfExpressionRows() + (m_hasConvertAction ? 1 : 0);
}

bool ExpressionsListController::isConvertRow(int row) const {
  return m_hasConvertAction && row == numberOfExpressionRows();
}

Poincare::Layout ExpressionsListController::layoutAtIndex(HighlightCell* cell,
                                                          int index) {
  assert(index >= 0 && index < k_maxNumberOfRows);
  ScrollableThreeLayoutsView::SubviewPosition position =
      static_cast<AdditionalResultCell*>(cell)
          ->label()
          ->selectedSubviewPosition();
  Layout layout;
  if (position == ScrollableThreeLayoutsView::SubviewPosition::Left) {
    // If the line is formula = exact, insert exact instead of formula
    if (!m_exactLayouts[index].isUninitialized()) {
      layout = m_exactLayouts[index];
    } else {
      layout = m_layouts[index];
    }
  } else if (position == ScrollableThreeLayoutsView::SubviewPosition::Center) {
    layout = m_exactLayouts[index];
  } else {
    assert(position == ScrollableThreeLayoutsView::SubviewPosition::Right);
    layout = m_approximatedLayouts[index];
  }
  assert(!layout.isUninitialized());
  return layout;
}

Layout ExpressionsListController::GetExactLayoutFromExpression(
    const UserExpression& e,
    const SimplificationParameters& simplificationParameters,
    Layout* approximate, bool* isStrictlyEqual) {
  assert(!e.isUninitialized());
  UserExpression approximateExpression, exactExpression;
  SimplificationParameters tempParameters = simplificationParameters;
  tempParameters.projectionPolicy.symbolic =
      SymbolicComputation::ReplaceAllSymbols;
  e.cloneAndSimplifyAndApproximate(&exactExpression, &approximateExpression,
                                   tempParameters);
  assert(!exactExpression.isUninitialized() &&
         !approximateExpression.isUninitialized());
  Layout approximateLayout = Shared::PoincareHelpers::CreateLayout(
      approximateExpression, simplificationParameters.user.context,
      App::k_useTenPower);
  Layout exactLayout =
      exactExpression.isUninitialized()
          ? approximateLayout
          : Shared::PoincareHelpers::CreateLayout(
                exactExpression, simplificationParameters.user.context,
                App::k_useTenPower);
  if (approximate) {
    // TODO_PCJ: Factorize with CAS::ShouldOnlyDisplayApproximation
    if (approximateExpression.isUndefined()) {
      // Hide exact layout if approximation is undef (e.g tan(1.5707963267949))
      exactLayout = Layout();
      *approximate = approximateLayout;
    }
    /* Make it editable to compare equivalent layouts. */
    else if (exactLayout.isIdenticalTo(approximateLayout, true)) {
      *approximate = Layout();
    } else {
      *approximate = approximateLayout;
      if (isStrictlyEqual) {
        *isStrictlyEqual = Poincare::IsCalculationOutputStrictEquality(
            exactExpression, approximateExpression,
            SharedGlobalPrefs().numberOfSignificantDigits(),
            simplificationParameters);
      }
    }
  }
  return exactLayout;
}

void ExpressionsListController::openConverter() {
  AppsContainer* container = AppsContainer::sharedAppsContainer();
  for (int i = 0; i < container->numberOfBuiltinApps(); i++) {
    Escher::App::Snapshot* snapshot = container->appSnapshotAtIndex(i);
    if (snapshot->descriptor()->name() == I18n::Message::ConverterApp) {
      static_cast<Converter::App::Snapshot*>(snapshot)->setInitialValue(
          m_convertValue,
          m_convertUnit[0] == '\0' ? nullptr : m_convertUnit,
          App::app()->snapshot());
      container->switchToBuiltinApp(snapshot);
      return;
    }
  }
  App::app()->displayWarning(I18n::Message::ExternalAppIncompatible);
}

}  // namespace Calculation
