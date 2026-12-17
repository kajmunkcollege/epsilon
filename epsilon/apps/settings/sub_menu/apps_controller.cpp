#include "apps_controller.h"

#include <apps/apps_container.h>
#include <apps/global_preferences.h>
#include <apps/home/apps_layout.h>
#include <apps/i18n.h>

#include <algorithm>
#include <assert.h>

using namespace Escher;

namespace Settings {

AppsController::AppsController(Responder* parentResponder)
    : GenericSubController(parentResponder) {}

const char* AppsController::title() const {
  return I18n::translate(I18n::Message::SettingsApps);
}

int AppsController::numberOfAppRows() const {
  return AppsContainer::sharedAppsContainer()->numberOfBuiltinApps() - 1;
}

int AppsController::numberOfRows() const { return numberOfAppRows() + 1; }

bool AppsController::hasValidCustomOrder() const {
  const GlobalPreferences& prefs = SharedGlobalPrefs();
  AppsContainer* container = AppsContainer::sharedAppsContainer();
  int count = numberOfAppRows();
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

void AppsController::fillCurrentOrder(uint8_t* order, int count) const {
  assert(order && count == numberOfAppRows());
  const GlobalPreferences& prefs = SharedGlobalPrefs();
  if (hasValidCustomOrder()) {
    for (int i = 0; i < count; i++) {
      order[i] = prefs.appOrderAtPosition(i);
    }
    return;
  }
  for (int i = 0; i < count; i++) {
    order[i] = Home::PermutedAppSnapshotIndex(i + 1);
  }
}

int AppsController::snapshotIndexAtPosition(int position) const {
  assert(position >= 0 && position < numberOfAppRows());
  uint8_t order[GlobalPreferences::k_maxBuiltinApps];
  fillCurrentOrder(order, numberOfAppRows());
  return order[position];
}

int AppsController::typeAtRow(int row) const {
  assert(row >= 0 && row < numberOfRows());
  if (row == numberOfAppRows()) {
    return k_helpCellType;
  }
  return row == numberOfAppRows() - 1 ? k_fixedCellType : k_switchCellType;
}

HighlightCell* AppsController::reusableCell(int index, int type) {
  if (type == k_switchCellType) {
    assert(index >= 0 && index < k_numberOfReusableSwitchCells);
    return &m_switchCells[index];
  }
  assert(index == 0);
  if (type == k_fixedCellType) {
    return &m_settingsCell;
  }
  assert(type == k_helpCellType);
  return &m_helpCell;
}

int AppsController::reusableCellCount(int type) const {
  switch (type) {
    case k_switchCellType:
      return k_numberOfReusableSwitchCells;
    case k_fixedCellType:
    case k_helpCellType:
      return 1;
    default:
      assert(false);
      return 0;
  }
}

void AppsController::fillCellForRow(HighlightCell* cell, int row) {
  if (row == numberOfAppRows()) {
    m_helpCell.label()->setMessage(I18n::Message::SettingsAppsMoveHint);
    return;
  }

  AppsContainer* container = AppsContainer::sharedAppsContainer();
  int snapshotIndex = snapshotIndexAtPosition(row);
  I18n::Message appName =
      container->appSnapshotAtIndex(snapshotIndex)->descriptor()->name();
  if (row == numberOfAppRows() - 1) {
    m_settingsCell.label()->setMessage(appName);
    m_settingsCell.subLabel()->setMessage(
        I18n::Message::SettingsAppsAlwaysVisible);
    return;
  }

  SwitchCell* appCell = static_cast<SwitchCell*>(cell);
  appCell->label()->setMessage(appName);
  appCell->accessory()->setState(
      SharedGlobalPrefs().builtinAppIsVisible(snapshotIndex));
}

KDCoordinate AppsController::nonMemoizedRowHeight(int row) {
  switch (typeAtRow(row)) {
    case k_switchCellType: {
      SwitchCell tempCell;
      return protectedNonMemoizedRowHeight(&tempCell, row);
    }
    case k_fixedCellType: {
      FixedCell tempCell;
      return protectedNonMemoizedRowHeight(&tempCell, row);
    }
    default: {
      HelpCell tempCell;
      return protectedNonMemoizedRowHeight(&tempCell, row);
    }
  }
}

void AppsController::moveSelectedApp(int offset) {
  int row = selectedRow();
  int fixedRow = numberOfAppRows() - 1;
  int destination = row + offset;
  if (row < 0 || row >= fixedRow || destination < 0 ||
      destination >= fixedRow) {
    return;
  }

  uint8_t order[GlobalPreferences::k_maxBuiltinApps];
  int count = numberOfAppRows();
  fillCurrentOrder(order, count);
  std::swap(order[row], order[destination]);
  GlobalPreferences::SharedGlobalPreferences()->setAppOrder(order, count);
  m_selectableListView.reloadData();
  selectRow(destination);
}

bool AppsController::handleEvent(Ion::Events::Event event) {
  if (event == Ion::Events::ShiftUp || event == Ion::Events::ShiftDown) {
    moveSelectedApp(event == Ion::Events::ShiftUp ? -1 : 1);
    return true;
  }

  int row = selectedRow();
  if (row >= 0 && row < numberOfAppRows() - 1) {
    AbstractMenuCell* cell =
        static_cast<AbstractMenuCell*>(m_selectableListView.cell(row));
    if (cell && cell->canBeActivatedByEvent(event)) {
      int snapshotIndex = snapshotIndexAtPosition(row);
      GlobalPreferences* prefs = GlobalPreferences::SharedGlobalPreferences();
      prefs->setBuiltinAppVisible(
          snapshotIndex, !prefs->builtinAppIsVisible(snapshotIndex));
      m_selectableListView.reloadSelectedCell();
      return true;
    }
  }
  return GenericSubController::handleEvent(event);
}

}  // namespace Settings
