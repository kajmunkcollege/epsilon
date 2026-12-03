#include "clipboard_history_controller.h"

#include <apps/apps_container.h>
#include <apps/global_preferences.h>
#include <apps/i18n.h>
#include <assert.h>
#include <cmath>
#include <escher/app.h>
#include <escher/metric.h>
#include <ion/clipboard.h>

namespace {
constexpr KDMargins k_clipboardHistoryMargins = {12, 20, 12, 40};
}

bool ClipboardHistoryController::AnimatedSelectableListView::handleEvent(
    Ion::Events::Event event) {
  KDPoint start = contentOffset();
  bool handled = SelectableListView::handleEvent(event);
  KDPoint target = contentOffset();
  if (!handled || !event.isMoveEvent() || start == target ||
      !SharedGlobalPrefs().animationsEnabled()) {
    return handled;
  }
  constexpr int k_animationFrames = 8;
  setContentOffset(start);
  for (int frame = 1; frame <= k_animationFrames; frame++) {
    float progress = static_cast<float>(frame) / k_animationFrames;
    float easedProgress = progress * progress * (3.f - 2.f * progress);
    KDPoint offset(
        static_cast<KDCoordinate>(std::lround(
            start.x() + (target.x() - start.x()) * easedProgress)),
        static_cast<KDCoordinate>(std::lround(
            start.y() + (target.y() - start.y()) * easedProgress)));
    setContentOffset(offset);
    AppsContainer::sharedAppsContainer()->redrawWindow();
  }
  return handled;
}

ClipboardHistoryController::ClipboardHistoryController()
    : StackViewController::Custom<1>(
          nullptr, &m_listController, Escher::StackView::Style::PurpleWhite),
      m_listController(this) {}

void ClipboardHistoryController::open() {
  Escher::Clipboard::SharedClipboard()->storedText();
  m_listController.prepare();
  Escher::App::app()->displayModalViewController(
      this, KDGlyph::k_alignCenter, KDGlyph::k_alignCenter,
      k_clipboardHistoryMargins);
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
      KDSize(Ion::Display::Width - k_clipboardHistoryMargins.width(), 0));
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
  Poincare::Layout layout =
      clipboard->historyCount() == 0
          ? Poincare::Layout::String(
                I18n::translate(I18n::Message::ClipboardEmpty))
          : clipboard->historyLayoutAtIndex(row);
  historyCell->label()->setLayout(layout);
  historyCell->label()->setFont(KDFont::Size::Large);
  historyCell->label()->setAlignment(KDGlyph::k_alignLeft,
                                     KDGlyph::k_alignCenter);
  historyCell->label()->setHorizontalMargin(
      Escher::Metric::LayoutViewMargin);
}

bool ClipboardHistoryController::ListController::canSelectCellAtRow(int row) {
  return row < Escher::Clipboard::SharedClipboard()->historyCount();
}

KDCoordinate ClipboardHistoryController::ListController::nonMemoizedRowHeight(
    int row) {
  HistoryCell tempCell;
  tempCell.label()->setFont(KDFont::Size::Large);
  tempCell.label()->setAlignment(KDGlyph::k_alignLeft,
                                 KDGlyph::k_alignCenter);
  tempCell.label()->setHorizontalMargin(Escher::Metric::LayoutViewMargin);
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
