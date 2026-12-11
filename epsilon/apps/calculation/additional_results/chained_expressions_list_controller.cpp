#include "chained_expressions_list_controller.h"

#include "../app.h"
#include "expressions_list_controller.h"

using namespace Poincare;
using namespace Escher;

namespace Calculation {

void ChainedExpressionsListController::viewDidDisappear() {
  if (m_tail) {
    m_tail->viewDidDisappear();
  }
  ExpressionsListController::viewDidDisappear();
}

void ChainedExpressionsListController::handleResponderChainEvent(
    Responder::ResponderChainEvent event) {
  if (event.type == ResponderChainEventType::HasBecomeFirst) {
    /* Width needs to be reinit if tail of controller changed and wasn't already
     * initialized. */
    initWidth(m_listController.selectableListView());
    ExpressionsListController::handleResponderChainEvent(event);
  } else {
    ExpressionsListController::handleResponderChainEvent(event);
  }
}

int ChainedExpressionsListController::reusableCellCount(int type) const {
  return ExpressionsListController::reusableCellCount(type) +
         (m_tail ? m_tail->reusableCellCount(type) : 0);
}

HighlightCell* ChainedExpressionsListController::reusableCell(int index,
                                                              int type) {
  if (type == k_convertCellType) {
    return ExpressionsListController::reusableCell(index, type);
  }
  if (type != k_expressionCellType) {
    assert(m_tail);
    return m_tail->reusableCell(index, type);
  }
  int numberOfOwnedCells = ExpressionsListController::reusableCellCount(type);
  if (index >= numberOfOwnedCells) {
    assert(m_tail);
    return m_tail->reusableCell(index - numberOfOwnedCells, type);
  }
  return ExpressionsListController::reusableCell(index, type);
}

void ChainedExpressionsListController::initWidth(Escher::TableView* tableView) {
  ExpressionsListController::initWidth(tableView);
  if (m_tail) {
    m_tail->initWidth(tableView);
  }
}

int ChainedExpressionsListController::typeAtRow(int row) const {
  int ownRows = ExpressionsListController::numberOfExpressionRows();
  int tailRows = m_tail ? m_tail->numberOfRows() : 0;
  if (row < ownRows) {
    return ExpressionsListController::typeAtRow(row);
  }
  if (row < ownRows + tailRows) {
    return m_tail->typeAtRow(row - ownRows);
  }
  assert(isConvertRow(row));
  return k_convertCellType;
}

KDCoordinate ChainedExpressionsListController::nonMemoizedRowHeight(int row) {
  int ownRows = ExpressionsListController::numberOfExpressionRows();
  int tailRows = m_tail ? m_tail->numberOfRows() : 0;
  if (row < ownRows) {
    return ExpressionsListController::nonMemoizedRowHeight(row);
  }
  if (row < ownRows + tailRows) {
    return m_tail->nonMemoizedRowHeight(row - ownRows);
  }
  assert(isConvertRow(row));
  return convertRowHeight();
}

void ChainedExpressionsListController::fillCellForRow(HighlightCell* cell,
                                                      int row) {
  int ownRows = ExpressionsListController::numberOfExpressionRows();
  int tailRows = m_tail ? m_tail->numberOfRows() : 0;
  if (row < ownRows) {
    return ExpressionsListController::fillCellForRow(cell, row);
  }
  if (row < ownRows + tailRows) {
    return m_tail->fillCellForRow(cell, row - ownRows);
  }
  assert(isConvertRow(row));
  return fillConvertCell(cell);
}

int ChainedExpressionsListController::numberOfRows() const {
  int tailRows = m_tail ? m_tail->numberOfRows() : 0;
  return ExpressionsListController::numberOfExpressionRows() + tailRows +
         (hasConvertAction() ? 1 : 0);
}

bool ChainedExpressionsListController::isConvertRow(int row) const {
  int tailRows = m_tail ? m_tail->numberOfRows() : 0;
  return hasConvertAction() &&
         row == ExpressionsListController::numberOfExpressionRows() +
                    tailRows;
}

Layout ChainedExpressionsListController::layoutAtIndex(HighlightCell* cell,
                                                       int index) {
  int ownRows = ExpressionsListController::numberOfExpressionRows();
  int tailRows = m_tail ? m_tail->numberOfRows() : 0;
  if (index < ownRows) {
    return ExpressionsListController::layoutAtIndex(cell, index);
  }
  if (index < ownRows + tailRows) {
    return m_tail->layoutAtIndex(cell, index - ownRows);
  }
  assert(isConvertRow(index));
  return Layout();
}

}  // namespace Calculation
