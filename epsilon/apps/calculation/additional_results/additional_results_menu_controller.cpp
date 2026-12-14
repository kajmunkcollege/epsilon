#include "additional_results_menu_controller.h"

#include <apps/apps_container.h>
#include <apps/converter/app.h>
#include <assert.h>
#include <escher/app.h>
#include <escher/metric.h>

#include "../app.h"
#include "expressions_list_controller.h"

namespace Calculation {

using namespace Escher;

AdditionalResultsMenuController::AdditionalResultsMenuController()
    : ViewController(nullptr),
      m_selectableListView(this, this, this, this),
      m_additionalResults(nullptr),
      m_conversionValue(0.0) {
  m_selectableListView.resetMargins();
}

void AdditionalResultsMenuController::setOptions(
    ExpressionsListController* additionalResults, double conversionValue) {
  m_additionalResults = additionalResults;
  m_conversionValue = conversionValue;
  // Data is refreshed in viewWillAppear, once this controller is active.
}

const char* AdditionalResultsMenuController::title() const {
  return I18n::translate(I18n::Message::AdditionalResults);
}

int AdditionalResultsMenuController::numberOfRows() const {
  return m_additionalResults ? 2 : 1;
}

HighlightCell* AdditionalResultsMenuController::reusableCell(int index,
                                                              int type) {
  assert(type == 0 && index >= 0 && index < 2);
  return &m_cells[index];
}

int AdditionalResultsMenuController::reusableCellCount(int type) const {
  assert(type == 0);
  return 2;
}

void AdditionalResultsMenuController::fillCellForRow(HighlightCell* cell,
                                                     int row) {
  MenuCell<MessageTextView>* menuCell = static_cast<MenuCell<MessageTextView>*>(cell);
  if (!m_additionalResults) {
    menuCell->label()->setMessage(I18n::Message::Convert);
  } else {
    menuCell->label()->setMessage(row == 0 ? I18n::Message::AdditionalResults
                                           : I18n::Message::Convert);
  }
}

KDCoordinate AdditionalResultsMenuController::nonMemoizedRowHeight(int row) {
  MenuCell<MessageTextView> tempCell;
  return protectedNonMemoizedRowHeight(&tempCell, row);
}

void AdditionalResultsMenuController::viewWillAppear() {
  ViewController::viewWillAppear();
  selectRow(0);
  // Restore the selected cell without changing the first responder while the
  // modal transition is still being prepared.
  m_selectableListView.reloadData(false);
}

bool AdditionalResultsMenuController::handleEvent(Ion::Events::Event event) {
  if (event == Ion::Events::OK || event == Ion::Events::EXE) {
    if (m_additionalResults && selectedRow() == 0) {
      App::app()->displayModalViewController(
          m_additionalResults, 0.f, 0.f, Metric::PopUpMarginsNoBottom);
    } else {
      openConverter();
    }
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
          m_conversionValue);
      container->switchToBuiltinApp(snapshot);
      return;
    }
  }
  App::app()->displayWarning(I18n::Message::ExternalAppIncompatible);
}

}  // namespace Calculation
