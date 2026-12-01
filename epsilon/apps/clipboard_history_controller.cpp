#include "clipboard_history_controller.h"

#include <apps/i18n.h>
#include <assert.h>
#include <escher/app.h>
#include <escher/metric.h>
#include <ion/clipboard.h>

ClipboardHistoryController::ClipboardHistoryController()
    : SelectableListViewController(nullptr) {
  for (int i = 0; i < k_numberOfCells; i++) {
    m_cells[i].label()->setFont(KDFont::Size::Small);
  }
}

void ClipboardHistoryController::open() {
  Escher::Clipboard::SharedClipboard()->storedText();
  m_selectableListView.setSize(
      KDSize(Ion::Display::Width - Escher::Metric::PopUpMargins.width(), 0));
  m_selectableListView.resetMargins();
  m_selectableListView.hideScrollBars();
  m_selectableListView.reloadData(false);
  Escher::App::app()->displayModalViewController(
      this, KDGlyph::k_alignCenter, KDGlyph::k_alignCenter,
      Escher::Metric::PopUpMargins);
  m_selectableListView.selectCell(1);
}

int ClipboardHistoryController::numberOfRows() const {
  int count = Escher::Clipboard::SharedClipboard()->historyCount();
  return 1 + (count > 0 ? count : 1);
}

Escher::HighlightCell* ClipboardHistoryController::reusableCell(int index,
                                                                 int type) {
  assert(type == 0);
  assert(0 <= index && index < k_numberOfCells);
  return &m_cells[index];
}

int ClipboardHistoryController::reusableCellCount(int type) const {
  assert(type == 0);
  return k_numberOfCells;
}

void ClipboardHistoryController::fillCellForRow(Escher::HighlightCell* cell,
                                                int row) {
  HistoryCell* historyCell = static_cast<HistoryCell*>(cell);
  Escher::Clipboard* clipboard = Escher::Clipboard::SharedClipboard();
  const char* text = row == 0
                         ? I18n::translate(I18n::Message::ClipboardHistory)
                         : (clipboard->historyCount() == 0
                                ? I18n::translate(I18n::Message::ClipboardEmpty)
                                : clipboard->historyTextAtIndex(row - 1));
  historyCell->label()->setText(text);
  historyCell->label()->setFont(row == 0 ? KDFont::Size::Large
                                        : KDFont::Size::Small);
  historyCell->label()->setAlignment(
      row == 0 ? KDGlyph::k_alignCenter : KDGlyph::k_alignLeft,
      KDGlyph::k_alignCenter);
}

bool ClipboardHistoryController::canSelectCellAtRow(int row) {
  return row > 0;
}

KDCoordinate ClipboardHistoryController::nonMemoizedRowHeight(int row) {
  HistoryCell tempCell;
  tempCell.label()->setFont(row == 0 ? KDFont::Size::Large
                                     : KDFont::Size::Small);
  return protectedNonMemoizedRowHeight(&tempCell, row);
}

bool ClipboardHistoryController::handleEvent(Ion::Events::Event event) {
  if (event != Ion::Events::OK && event != Ion::Events::EXE) {
    return false;
  }
  int row = m_selectableListView.selectedRow();
  if (row <= 0) {
    return true;
  }
  Escher::App* app = Escher::App::app();
  Escher::Clipboard* clipboard = Escher::Clipboard::SharedClipboard();
  int historyIndex = row - 1;
  if (historyIndex < clipboard->historyCount()) {
    clipboard->restoreHistoryItem(historyIndex);
    Ion::Clipboard::sendBufferToSystemClipboard();
    app->modalViewController()->dismissModal();
    app->processEvent(Ion::Events::Paste);
  } else {
    app->modalViewController()->dismissModal();
  }
  return true;
}
