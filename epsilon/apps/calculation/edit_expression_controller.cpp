#include "edit_expression_controller.h"

#include <apps/global_preferences.h>
#include <apps/shared/global_store.h>
#include <assert.h>

#include <algorithm>
#include <ion/display.h>
#include <poincare/exception_checkpoint.h>
#include <poincare/helpers/expression_equal_sign.h>
#include <poincare/k_tree.h>
#include <poincare/preferences.h>
#include <poincare/print.h>
#include <poincare/symbol_context.h>

#include "app.h"
#include "calculation/calculation_store.h"

using namespace Shared;
using namespace Poincare;
using namespace Escher;

namespace Calculation {

EditExpressionController::ContentView::ContentView(
    Responder* parentResponder, CalculationSelectableListView* subview,
    LayoutFieldDelegate* layoutFieldDelegate)
    : View(),
      m_mainView(subview),
      m_previewView(nullptr),
      m_previewVisible(false),
      m_expressionInputBar(parentResponder, layoutFieldDelegate) {
  m_previewView.setEven(true);
}

View* EditExpressionController::ContentView::subviewAtIndex(int index) {
  assert(index >= 0 && index < numberOfSubviews());
  if (index == 0) {
    return m_mainView;
  }
  if (index == 1) {
    return &m_previewView;
  }
  assert(index == 2);
  return &m_expressionInputBar;
}

void EditExpressionController::ContentView::layoutSubviews(bool force) {
  KDCoordinate inputViewFrameHeight =
      m_expressionInputBar.minimalSizeForOptimalDisplay().height();
  KDCoordinate availableHeight = bounds().height() - inputViewFrameHeight;
  KDCoordinate previewHeight =
      m_previewVisible
          ? std::min(m_previewView.minimalHeightForOptimalDisplay(),
                     std::max<KDCoordinate>(availableHeight, 0))
          : 0;
  KDCoordinate mainViewHeight =
      std::max<KDCoordinate>(availableHeight - previewHeight, 0);
  setChildFrame(m_mainView,
                KDRect(0, 0, bounds().width(), mainViewHeight), force);
  setChildFrame(&m_previewView,
                KDRect(0, mainViewHeight, bounds().width(), previewHeight),
                force);
  KDRect inputViewFrame(0, bounds().height() - inputViewFrameHeight,
                        bounds().width(), inputViewFrameHeight);
  setChildFrame(&m_expressionInputBar, inputViewFrame, force);
}

void EditExpressionController::ContentView::preparePreviewUpdate() {
  m_previewView.resetMemoization();
}

void EditExpressionController::ContentView::setPreview(
    const Layout& inputLayout, const Layout& outputLayout, bool approximate,
    bool visible) {
  /* Remember whether the history was bottom-aligned before the preview changes
   * the available height. Otherwise its old offset can leave the last rows
   * underneath the newly enlarged preview. */
  bool historyWasAtBottom = m_mainView->isScrolledToBottom();
  m_previewVisible = visible;
  if (visible) {
    m_previewView.setEven(m_mainView->totalNumberOfRows() % 2 == 0);
    m_previewView.setPreview(inputLayout, outputLayout, approximate);
  } else {
    m_previewView.resetMemoization();
  }
  layoutSubviews();
  m_mainView->didChangeSelectionAndDidScroll(historyWasAtBottom);
  markWholeFrameAsDirty();
}

void EditExpressionController::ContentView::reload() {
  layoutSubviews();
  markWholeFrameAsDirty();
}

EditExpressionController::EditExpressionController(
    Responder* parentResponder, HistoryController* historyController,
    CalculationStore* calculationStore)
    : ViewController(parentResponder),
      m_historyController(historyController),
      m_calculationStore(calculationStore),
      m_contentView(this,
                    static_cast<CalculationSelectableListView*>(
                        m_historyController->view()),
                    this) {}

void EditExpressionController::insertLayout(const Layout& layout) {
  App::app()->setFirstResponder(this);
  m_contentView.layoutField()->updateCursorBeforeInsertion();
  m_contentView.layoutField()->insertLayoutAtCursor(layout, true);
}

void EditExpressionController::handleResponderChainEvent(
    Responder::ResponderChainEvent event) {
  if (event.type == ResponderChainEventType::HasBecomeFirst) {
    m_contentView.mainView()->scrollToBottom();
    m_contentView.layoutField()->setEditing(true);
    App::app()->setFirstResponder(m_contentView.layoutField());
  } else {
    ViewController::handleResponderChainEvent(event);
  }
}

void EditExpressionController::restoreInput() {
  App::Snapshot* snap = App::app()->snapshot();
  m_contentView.layoutField()->restoreContent(
      snap->cacheBuffer(), *snap->cacheBufferInformationAddress(),
      snap->cacheCursorOffset(), snap->cacheCursorPosition());
  if (SharedGlobalPrefs().editionMode() ==
          GlobalPreferences::EditionMode::Edition1D &&
      !m_contentView.layoutField()->layout().isCodePointsString()) {
    // Restored input is incompatible with edition mode.
    m_contentView.layoutField()->clearLayout();
    memoizeInput();
  }
  refreshPreview();
}

void EditExpressionController::memoizeInput() {
  App::Snapshot* snap = App::app()->snapshot();
  *snap->cacheBufferInformationAddress() =
      m_contentView.layoutField()->dumpContent(
          snap->cacheBuffer(), k_cacheBufferSize, snap->cacheCursorOffset(),
          snap->cacheCursorPosition());
}

void EditExpressionController::viewWillAppear() {
  m_historyController->viewWillAppear();
  App::app()->defaultToolbox()->setExtraCellsDataSource(
      &m_calculationToolboxDataSource);
}

void EditExpressionController::viewDidDisappear() {
  App::app()->defaultToolbox()->setExtraCellsDataSource(nullptr);
}

bool EditExpressionController::layoutFieldDidReceiveEvent(
    ::LayoutField* layoutField, Ion::Events::Event event) {
  assert(m_contentView.layoutField() == layoutField);
  if (event == Ion::Events::Up) {
    if (m_calculationStore->numberOfCalculations() > 0) {
      clearLastInput();
      layoutField->setEditing(false);
      App::app()->setFirstResponder(m_historyController);
    }
    return true;
  }
  if (event == Ion::Events::Clear && layoutField->isEmpty()) {
    clearLastInput();
    m_calculationStore->deleteAll();
    m_historyController->reload();
    return true;
  }
  if (event == Ion::Events::Toolbox) {
    m_calculationToolboxDataSource.toggleAngleUnitsDisplay(
        m_contentView.layoutField()->containsTrigFunction());
  }
  return MathLayoutFieldDelegate::layoutFieldDidReceiveEvent(layoutField,
                                                             event);
}

void EditExpressionController::layoutFieldDidHandleEvent(
    Escher::LayoutField* layoutField) {
  assert(m_contentView.layoutField() == layoutField);
  /* Memoize on all handled event, even if the text did not change, to properly
   * update the cursor position. */
  memoizeInput();
  refreshPreview();
}

bool EditExpressionController::layoutFieldDidFinishEditing(
    ::LayoutField* layoutField, Ion::Events::Event event) {
  assert(!layoutField->isEditing());
  assert(m_contentView.layoutField() == layoutField);
  assert(&layoutField->context() == &GlobalContextAccessor::Context());
  CalculationStore::AnsContext ansContext =
      m_calculationStore->createAnsContext();
  if (!layoutField->isEmpty()) {
    m_lastInput = layoutField->layout().clone();
  }
  Layout layout = layoutField->isEmpty() ? m_lastInput : layoutField->layout();
  if (layout.isUninitialized() ||
      !isAcceptableLayoutOrWarning(layout, ansContext)) {
    return false;
  }
  assert(!layout.isUninitialized());
  // TODO layout is parsed twice : in isAcceptableLayoutOrWarning and in push
  Calculation* calculation = m_calculationStore->push(layout).pointer();
  if (calculation) {
    HistoryViewCell::ComputeCalculationHeights(calculation);
    m_historyController->reload(false);
    layoutField->clearAndSetEditing(true);
    refreshPreview();
    return true;
  }
  return false;
}

void EditExpressionController::layoutFieldDidChangeSize(
    ::LayoutField* layoutField) {
  assert(m_contentView.layoutField() == layoutField);
  if (layoutField->inputViewHeightDidChange()) {
    /* Reload the whole view only if the LayoutField's height did actually
     * change. */
    reloadView();
  } else {
    /* The input view is already at maximal size so we do not need to relayout
     * the view underneath, but the view inside the input view might still need
     * to be relayouted.
     * We force the relayout because the frame stays the same but we need to
     * propagate a relayout to the content of the field scroll view. */
    layoutField->layoutSubviews(true);
  }
}

bool EditExpressionController::isAcceptableExpression(
    const Poincare::UserExpression& expression,
    const SymbolContext& symbolContext) {
  if (expression.isUninitialized()) {
    return false;
  }
  // Replace ans with its value and check layout
  UserExpression exp = expression.clone();
  m_calculationStore->replaceAnsInExpression(exp);

  assert(!exp.isUninitialized());
  Layout layout =
      exp.createLayout(Preferences::PrintFloatMode::Decimal,
                       PrintFloat::k_maxNumberOfSignificantDigits,
                       symbolContext, OMG::Base::Decimal, App::k_useTenPower);
  assert(!layout.isUninitialized());
  layout = layout.cloneWithoutMargins();
  exp = UserExpression::Parse(layout, symbolContext);
  // Replacing Ans made the expression un-parsable.
  return !exp.isUninitialized();
}

void EditExpressionController::refreshPreview() {
  LayoutField* layoutField = m_contentView.layoutField();
  const Layout& inputLayout = layoutField->layout();
  if (layoutField->isEmpty()) {
    m_contentView.setPreview(Layout(), Layout(), false, false);
    return;
  }

  /* Release the previous temporary layouts before computing the next preview,
   * so repeated key presses do not keep old results in the Poincare pool. */
  m_contentView.preparePreviewUpdate();
  OutputExpressions outputs;
  Layout outputLayout;
  ComplexFormat previewComplexFormat = SharedGlobalPrefs().complexFormat();
  bool approximate = true;
  if (m_calculationStore->computePreview(inputLayout, &outputs,
                                         &previewComplexFormat)) {
    /* Compare the displayed values mathematically, not by their internal tree
     * representation. This prevents values such as 1+1 and 2 from being
     * incorrectly marked as approximate. A store expression is excluded
     * because the committed store path resolves it before comparing outputs. */
    if (!outputs.exact.isUninitialized() &&
        !outputs.approximate.isUninitialized() && !outputs.exact.isStore()) {
      ExceptionCheckpoint equalityCheckpoint;
      if (ExceptionRun(equalityCheckpoint)) {
        approximate = !IsCalculationOutputStrictEquality(
            outputs.exact, outputs.approximate,
            SharedGlobalPrefs().numberOfSignificantDigits(),
            SimplificationParameters{
                .user = {.complexFormat = previewComplexFormat,
                         .angleUnit = SharedGlobalPrefs().angleUnit()},
                .allowedDimensions = AllowedDimensions::Any()});
      }
    }
    const UserExpression& output =
        approximate ? outputs.approximate : outputs.exact;
    ExceptionCheckpoint checkpoint;
    if (ExceptionRun(checkpoint)) {
      if (approximate) {
        outputLayout = output.createLayout(
            SharedGlobalPrefs().displayMode(),
            SharedGlobalPrefs().numberOfSignificantDigits(),
            GlobalContextAccessor::Context(), OMG::Base::Decimal,
            App::k_useTenPower, false, false,
            PrintFloat::DecimalModeThreshold::Small);
      } else {
        outputLayout = output.createLayout(
            Preferences::PrintFloatMode::Decimal,
            PrintFloat::k_maxNumberOfSignificantDigits,
            GlobalContextAccessor::Context(), OMG::Base::Decimal,
            App::k_useTenPower, false, false,
            PrintFloat::DecimalModeThreshold::Small);
      }
    }
  }
  m_contentView.setPreview(inputLayout, outputLayout, approximate, true);
}

void EditExpressionController::reloadView() {
  m_contentView.reload();
  m_historyController->reload(false);
}

}  // namespace Calculation
