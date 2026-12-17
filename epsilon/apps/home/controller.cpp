#include "controller.h"

#include <apps/apps_container.h>
#include <apps/exam_mode_manager.h>
#include <apps/global_preferences.h>
#include <apps/home/apps_layout.h>
#include <ion/keyboard/layout_events.h>
#include <poincare/preferences.h>

#include "app.h"

extern "C" {
#include <assert.h>
}

using namespace Escher;
using namespace Poincare;

namespace Home {

Controller::ContentView::ContentView(
    Controller* controller, SelectableTableViewDataSource* selectionDataSource)
    : m_selectableTableView(controller, controller, selectionDataSource,
                            controller) {
  m_selectableTableView.setVerticalCellOverlap(0);
  m_selectableTableView.setMargins(k_margins);
  m_selectableTableView.setBackgroundColor(ThemeComponent::DefaultBackground);
  m_selectableTableView.decorator()->setVerticalMargins(
      {k_indicatorMargin, k_indicatorMargin - k_bottomMargin});
}

SelectableTableView* Controller::ContentView::selectableTableView() {
  return &m_selectableTableView;
}

void Controller::ContentView::reloadBottomRow(
    SimpleTableViewDataSource* dataSource, int lastIconColumn) {
  /* We mark the missing icons on the last row as dirty. */
  for (int i = lastIconColumn + 1; i < dataSource->numberOfColumns(); i++) {
    markRectAsDirty(KDRect(dataSource->columnWidth(0) * i,
                           dataSource->rowHeight(0), dataSource->columnWidth(0),
                           dataSource->rowHeight(0)));
  }
}

View* Controller::ContentView::subviewAtIndex(int index) {
  assert(index == 0);
  return &m_selectableTableView;
}

void Controller::ContentView::layoutSubviews(bool force) {
  /* Selectable table view's bottom margin is used for vertical scroll: we
   * scroll to the selected cell's farthest pixel + bottom margin. For home app,
   * instead of having a bottom margin, we reduce the frame of the selectable
   * table view and ContentView::drawRect will take care of drawing the white
   * pixels at the bottom of the screen. */
  KDRect frame =
      KDRect(KDPointZero, bounds().width(), bounds().height() - k_bottomMargin);
  setChildFrame(&m_selectableTableView, frame, force);
}

Controller::Controller(Responder* parentResponder,
                       SelectableTableViewDataSource* selectionDataSource)
    : ViewController(parentResponder), m_view(this, selectionDataSource) {}

bool Controller::handleEvent(Ion::Events::Event event) {
  if (event == Ion::Events::OK || event == Ion::Events::EXE) {
    switchToSelectedApp();
    return true;
  }
  if (event == Ion::Events::Home || event == Ion::Events::Back) {
    m_view.selectableTableView()->selectCellAtLocation(0, 0);
    return true;
  }
  if (event == Ion::Events::Right &&
      selectionDataSource()->selectedRow() < numberOfRows() - 1) {
    m_view.selectableTableView()->selectCellAtLocation(
        0, selectionDataSource()->selectedRow() + 1);
    return true;
  }
  if (event == Ion::Events::Left && selectionDataSource()->selectedRow() > 0) {
    m_view.selectableTableView()->selectCellAtLocation(
        k_numberOfColumns - 1, selectionDataSource()->selectedRow() - 1);
    return true;
  }
  // Handle keys from 0 to 9
  const char* eventTextPtr = event.text();
  if (eventTextPtr != nullptr && eventTextPtr[0] != 0 && eventTextPtr[1] == 0 &&
      eventTextPtr[0] >= '0' && eventTextPtr[0] <= '9') {
    int iconIndex;
    if (eventTextPtr[0] == '0') {
      // Settings app is the last visible builtin app
      iconIndex = numberOfIcons() - 1 -
                  AppsContainer::sharedAppsContainer()->numberOfExternalApps();
    } else {
      iconIndex = eventTextPtr[0] - '1';
    }
    if (iconIndex >= numberOfIcons()) {
      return false;
    }
    int col = columnOfIconAtIndex(iconIndex);
    int row = rowOfIconAtIndex(iconIndex);
    if (col == m_view.selectableTableView()->selectedColumn() &&
        row == m_view.selectableTableView()->selectedRow()) {
      // We were already on the selected app
      switchToSelectedApp();
      return true;
    }
    m_view.selectableTableView()->selectCellAtLocation(col, row);
    return true;
  }
  // Handle Down when less than 3 icons at last row
  if (event == Ion::Events::Down &&
      selectionDataSource()->selectedRow() == numberOfRows() - 2) {
    // Otherwise would have been handled by SelectableTableView
    assert(selectionDataSource()->selectedColumn() > columnOfLastIcon());
    m_view.selectableTableView()->selectCellAtLocation(columnOfLastIcon(),
                                                       numberOfRows() - 1);
    return true;
  }
  return false;
}

void Controller::handleResponderChainEvent(ResponderChainEvent event) {
  if (event.type == ResponderChainEventType::HasBecomeFirst) {
    int selectedRow = selectionDataSource()->selectedRow();
    int selectedColumn = selectionDataSource()->selectedColumn();
    if (selectedRow == -1) {
      m_view.selectableTableView()->selectCellAtLocation(0, 0);
    } else if (selectedRow >= numberOfRows()) {
      m_view.selectableTableView()->selectCellAtLocation(columnOfLastIcon(),
                                                        numberOfRows() - 1);
    } else if (selectedRow == numberOfRows() - 1 &&
               (selectedColumn < 0 || selectedColumn > columnOfLastIcon())) {
      m_view.selectableTableView()->selectCellAtLocation(columnOfLastIcon(),
                                                        selectedRow);
    }
    App::app()->setFirstResponder(m_view.selectableTableView());
  } else {
    ViewController::handleResponderChainEvent(event);
  }
}

HighlightCell* Controller::reusableCell(int index) {
  assert(0 <= index && index < reusableCellCount());
  return &m_reusableCells[index];
}

void Controller::fillCellForLocation(HighlightCell* cell, int column, int row) {
  AppCell* appCell = static_cast<AppCell*>(cell);
  AppsContainer* container = AppsContainer::sharedAppsContainer();
  int appIdx = indexOfAppAtColumnAndRow(column, row);
  int visibleBuiltinApps = numberOfVisibleBuiltinApps();
  if (appIdx > numberOfIcons()) {
    appCell->setVisible(false);
  } else {
    appCell->setVisible(true);
    if (appIdx <= visibleBuiltinApps) {
      int snapshotIndex =
          visibleBuiltinAppSnapshotIndexAtPosition(appIdx - 1);
      const ::App::Descriptor* descriptor =
          container->appSnapshotAtIndex(snapshotIndex)->descriptor();
      appCell->setBuiltinAppDescriptor(descriptor);
    } else {
      Ion::ExternalApps::App a = container->externalAppAtIndex(
          appIdx - visibleBuiltinApps - 1);
      appCell->setExternalApp(a);
    }
  }
}

bool Controller::hasValidCustomAppOrder() const {
  const GlobalPreferences& prefs = SharedGlobalPrefs();
  AppsContainer* container = AppsContainer::sharedAppsContainer();
  int count = container->numberOfBuiltinApps() - 1;
  if (!prefs.hasCustomAppOrder() || prefs.appOrderCount() != count ||
      count <= 0 || count > GlobalPreferences::k_maxBuiltinApps) {
    return false;
  }

  bool seen[GlobalPreferences::k_maxBuiltinApps + 1] = {};
  for (int position = 0; position < count; position++) {
    int index = prefs.appOrderAtPosition(position);
    if (index <= 0 || index >= container->numberOfBuiltinApps() ||
        index > GlobalPreferences::k_maxBuiltinApps || seen[index]) {
      return false;
    }
    seen[index] = true;
    bool isSettings =
        container->appSnapshotAtIndex(index)->descriptor()->name() ==
        I18n::Message::SettingsApp;
    if (isSettings != (position == count - 1)) {
      return false;
    }
  }
  return true;
}

int Controller::orderedAppSnapshotIndex(int position) const {
  AppsContainer* container = AppsContainer::sharedAppsContainer();
  int count = container->numberOfBuiltinApps() - 1;
  assert(position >= 0 && position < count);
  if (hasValidCustomAppOrder()) {
    return SharedGlobalPrefs().appOrderAtPosition(position);
  }
  return PermutedAppSnapshotIndex(position + 1);
}

int Controller::numberOfVisibleBuiltinApps() const {
  AppsContainer* container = AppsContainer::sharedAppsContainer();
  int count = container->numberOfBuiltinApps() - 1;
  int visibleCount = 0;
  for (int position = 0; position < count; position++) {
    int index = orderedAppSnapshotIndex(position);
    bool isSettings =
        container->appSnapshotAtIndex(index)->descriptor()->name() ==
        I18n::Message::SettingsApp;
    if (isSettings || SharedGlobalPrefs().builtinAppIsVisible(index)) {
      visibleCount++;
    }
  }
  assert(visibleCount > 0);
  return visibleCount;
}

int Controller::visibleBuiltinAppSnapshotIndexAtPosition(
    int visiblePosition) const {
  AppsContainer* container = AppsContainer::sharedAppsContainer();
  int count = container->numberOfBuiltinApps() - 1;
  int currentVisiblePosition = 0;
  for (int position = 0; position < count; position++) {
    int index = orderedAppSnapshotIndex(position);
    bool isSettings =
        container->appSnapshotAtIndex(index)->descriptor()->name() ==
        I18n::Message::SettingsApp;
    if (isSettings || SharedGlobalPrefs().builtinAppIsVisible(index)) {
      if (currentVisiblePosition == visiblePosition) {
        return index;
      }
      currentVisiblePosition++;
    }
  }
  assert(false);
  return 0;
}

int Controller::numberOfIcons() const {
  AppsContainer* container = AppsContainer::sharedAppsContainer();
  assert(container->numberOfApps() > 0);
  return numberOfVisibleBuiltinApps() + container->numberOfExternalApps();
}

void Controller::tableViewDidChangeSelectionAndDidScroll(
    SelectableTableView* t, int previousSelectedCol, int previousSelectedRow,
    KDPoint previousOffset, bool withinTemporarySelection) {
  assert(t == m_view.selectableTableView());
  /* If the number of icons is != 3*n, when we display the lowest row, no icons
   * are redrawn on the last cells, so the cells are not cleaned. We need to
   * redraw a white rect on these cells to hide the leftover icons. Ideally, we
   * would have redrawn all the background in white and then redraw visible
   * cells. However, the redrawing takes time and is visible at scrolling. Here,
   * we avoid the background complete redrawing but the code is a bit clumsy. */
  if (!withinTemporarySelection && t->selectedRow() == numberOfRows() - 1) {
    m_view.reloadBottomRow(this, columnOfLastIcon());
  }
}

SelectableTableViewDataSource* Controller::selectionDataSource() const {
  return App::app()->snapshot();
}

void Controller::switchToSelectedApp() {
  AppsContainer* container = AppsContainer::sharedAppsContainer();
  int appIdx = indexOfAppAtColumnAndRow(selectionDataSource()->selectedColumn(),
                                        selectionDataSource()->selectedRow());
  int visibleBuiltinApps = numberOfVisibleBuiltinApps();
  if (appIdx <= visibleBuiltinApps) {
    int snapshotIndex = visibleBuiltinAppSnapshotIndexAtPosition(appIdx - 1);
    ::App::Snapshot* selectedSnapshot =
        container->appSnapshotAtIndex(snapshotIndex);
    if (appIsForbidden(selectedSnapshot->descriptor()->name())) {
      App::app()->displayWarning(forbiddenAppMessage());
    } else {
      container->switchToBuiltinApp(selectedSnapshot);
    }
  } else {
    assert(ExamModeManager::ExamMode().ruleset() == ExamMode::Ruleset::Off);
    m_view.reload();
    Ion::ExternalApps::App a = container->externalAppAtIndex(
        appIdx - visibleBuiltinApps - 1);
    container->switchToExternalApp(a);
  }
}

bool Controller::appIsForbidden(I18n::Message appName) const {
  ExamMode examMode = ExamModeManager::ExamMode();
  return (appName == I18n::Message::CodeApp && examMode.forbidCodeApp()) ||
         (appName == I18n::Message::ElementsApp &&
          examMode.forbidElementsApp()) ||
         (appName == I18n::Message::SolverApp && examMode.forbidSolverApp());
}

I18n::Message Controller::forbiddenAppMessage() const {
  ExamMode mode = ExamModeManager::ExamMode();
  if (mode.ruleset() == ExamMode::Ruleset::PressToTest) {
    return I18n::Message::ForbiddenAppInPressToTestMode;
  }
  assert(mode.isActive());
  return I18n::Message::ForbiddenAppInExamMode;
}

}  // namespace Home
