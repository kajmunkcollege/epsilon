#include "clipboard_history_controller.h"

#include <apps/i18n.h>
#include <assert.h>
#include <escher/app.h>
#include <escher/metric.h>
#include <ion/clipboard.h>

ClipboardHistoryController::ClipboardHistoryController()
    : StackViewController::Custom<1>(
          nullptr, &m_listController, Escher::StackView::Style::PurpleWhite),
      m_listController(this) {}

void ClipboardHistoryController::open() {
  Escher::Clipboard::SharedClipboard()->storedText();
  m_listController.prepare();
  Escher::App::app()->displayModalViewController(
      this, KDGlyph::k_alignCenter, KDGlyph::k_alignCenter,
      Escher::Metric::PopUpMargins);
  if (Escher::Clipboard::SharedClipboard()->historyCount() > 0) {
    m_listController.selectableListView()->selectCell(0);
  }
}

ClipboardHistoryController::ListController::ListController(
    Escher::Responder* parentResponder)
    : SelectableListViewController(parentResponder) {}

const char* ClipboardHistoryController::ListController::title() const {
  return I18n::translate(I18n::Message::ClipboardHistory);
}

void ClipboardHistoryController::ListController::prepare() {
  m_selectableListView.setSize(
      KDSize(Ion::Display::Width - Escher::Metric::PopUpMargins.width(), 0));
  m_selectableListView.resetMargins();
  m_selectableListView.hideScrollBars();
  m_selectableListView.reloadData(false);
}

int ClipboardHistoryController::ListController::numberOfRows() const {
  int count = Escher::Clipboard::SharedClipboard()->historyCount();
  return count > 0 ? count : 1;
}

Escher::HighlightCell*
ClipboardHistoryController::ListController::reusableCell(int index, int type) {
  assert(type == 0);
  assert(0 <= index && index < k_numberOfCells);
  return &m_cells[index];
}

int ClipboardHistoryController::ListController::reusableCellCount(
    int type) const {
  assert(type == 0);
  return k_numberOfCells;
}

void ClipboardHistoryController::ListController::fillCellForRow(
    Escher::HighlightCell* cell, int row) {
  HistoryCell* historyCell = static_cast<HistoryCell*>(cell);
  Escher::Clipboard* clipboard = Escher::Clipboard::SharedClipboard();
  const char* text = clipboard->historyCount() == 0
                         ? I18n::translate(I18n::Message::ClipboardEmpty)
                         : clipboard->historyTextAtIndex(row);
  historyCell->label()->setText(text);
  historyCell->label()->setFont(KDFont::Size::Small);
  historyCell->label()->setAlignment(KDGlyph::k_alignLeft,
                                     KDGlyph::k_alignCenter);
}

bool ClipboardHistoryController::ListController::canSelectCellAtRow(int row) {
  return row < Escher::Clipboard::SharedClipboard()->historyCount();
}

KDCoordinate ClipboardHistoryController::ListController::nonMemoizedRowHeight(
    int row) {
  HistoryCell tempCell;
  tempCell.label()->setFont(KDFont::Size::Small);
  return protectedNonMemoizedRowHeight(&tempCell, row);
}

bool ClipboardHistoryController::ListController::handleEvent(
    Ion::Events::Event event) {
  if (event != Ion::Events::OK && event != Ion::Events::EXE) {
    return false;
  }
  int row = m_selectableListView.selectedRow();
  if (row < 0) {
    return true;
  }
  Escher::App* app = Escher::App::app();
  Escher::Clipboard* clipboard = Escher::Clipboard::SharedClipboard();
  if (row < clipboard->historyCount()) {
    clipboard->restoreHistoryItem(row);
    Ion::Clipboard::sendBufferToSystemClipboard();
    app->modalViewController()->dismissModal();
    app->processEvent(Ion::Events::Paste);
  } else {
    app->modalViewController()->dismissModal();
  }
  return true;
}
