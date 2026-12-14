#include "additional_results_menu_controller.h"

#include <apps/apps_container.h>
#include <apps/converter/app.h>
#include <assert.h>
#include <escher/app.h>
#include <escher/metric.h>

#include <string.h>

#include "../app.h"
#include "expressions_list_controller.h"

namespace Calculation {

using namespace Escher;

AdditionalResultsMenuController::AdditionalResultsMenuController()
    : ViewController(nullptr),
      m_selectableListView(this, this, this, this),
      m_conversionValue(0.0),
      m_conversionUnit{} {
  m_selectableListView.resetMargins();
}

void AdditionalResultsMenuController::setOptions(
    double conversionValue, const char* conversionUnit) {
  m_conversionValue = conversionValue;
  size_t i = 0;
  if (conversionUnit) {
    while (i < sizeof(m_conversionUnit) - 1 && conversionUnit[i]) {
      m_conversionUnit[i] = conversionUnit[i];
      i++;
    }
  }
  m_conversionUnit[i] = '\0';
  // Rebuild the list when the modal is laid out, not while it is hidden.
  m_selectableListView.selectRow(-1);
  m_selectableListView.resetSizeAndOffsetMemoization();
}

const char* AdditionalResultsMenuController::title() const {
  return I18n::translate(I18n::Message::AdditionalResults);
}

int AdditionalResultsMenuController::numberOfRows() const { return 1; }

HighlightCell* AdditionalResultsMenuController::reusableCell(int index,
                                                              int type) {
  assert(type == 0 && index == 0);
  return &m_cell;
}

int AdditionalResultsMenuController::reusableCellCount(int type) const {
  assert(type == 0);
  return 1;
}

void AdditionalResultsMenuController::fillCellForRow(HighlightCell* cell,
                                                     int row) {
  auto* menuCell = static_cast<
      MenuCell<MessageTextView, EmptyCellWidget, ChevronView>*>(cell);
  menuCell->label()->setMessage(I18n::Message::Convert);
}

KDCoordinate AdditionalResultsMenuController::nonMemoizedRowHeight(int row) {
  MenuCell<MessageTextView, EmptyCellWidget, ChevronView> tempCell;
  return protectedNonMemoizedRowHeight(&tempCell, row);
}

bool AdditionalResultsMenuController::handleEvent(Ion::Events::Event event) {
  if (selectedRow() == 0 &&
      (event == Ion::Events::OK || event == Ion::Events::EXE ||
       event == Ion::Events::Right)) {
    openConverter();
    return true;
  }
  return false;
}

void AdditionalResultsMenuController::handleResponderChainEvent(
    ResponderChainEvent event) {
  if (event.type == ResponderChainEventType::HasBecomeFirst) {
    App::app()->setFirstResponder(&m_selectableListView);
  } else {
    ViewController::handleResponderChainEvent(event);
  }
}

void AdditionalResultsMenuController::openConverter() {
  AppsContainer* container = AppsContainer::sharedAppsContainer();
  for (int i = 0; i < container->numberOfBuiltinApps(); i++) {
    Escher::App::Snapshot* snapshot = container->appSnapshotAtIndex(i);
    if (snapshot->descriptor()->name() == I18n::Message::ConverterApp) {
      static_cast<Converter::App::Snapshot*>(snapshot)->setInitialValue(
          m_conversionValue,
          m_conversionUnit[0] == '\0' ? nullptr : m_conversionUnit,
          App::app()->snapshot());
      container->switchToBuiltinApp(snapshot);
      return;
    }
  }
  App::app()->displayWarning(I18n::Message::ExternalAppIncompatible);
}

}  // namespace Calculation
