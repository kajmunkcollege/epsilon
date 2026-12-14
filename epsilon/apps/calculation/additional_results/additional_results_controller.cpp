#include "additional_results_controller.h"

#include <poincare/circuit_breaker_checkpoint.h>
#include <apps/converter/converter_controller.h>
#include <poincare/src/expression/dimension.h>
#include <poincare/src/expression/units/unit.h>

#include <cmath>
#include <string.h>

#include "../app.h"

using namespace Poincare;
using namespace Shared;

namespace Calculation {

namespace {

bool GetSimpleUnitSymbol(const UserExpression& expression,
                         const SymbolContext& symbolContext, char* buffer,
                         size_t bufferSize) {
  buffer[0] = '\0';
  if (!expression.hasUnit()) {
    return true;
  }
  const Internal::Dimension dimension =
      Internal::Dimension::Get(expression.tree(), symbolContext);
  if (!dimension.isUnit() || dimension.unit.vector.supportSize() != 1) {
    return false;
  }
  for (int i = 0; i < Internal::Units::SIVector::k_numberOfBaseUnits; i++) {
    int coefficient = dimension.unit.vector.coefficientAtIndex(i);
    if (coefficient != 0 && coefficient != 1) {
      return false;
    }
  }
  const Internal::Tree* unitNode = nullptr;
  for (const Internal::Tree* node : expression.tree()->selfAndDescendants()) {
    if (node->isUnit()) {
      if (unitNode) {
        return false;
      }
      unitNode = node;
    }
  }
  if (!unitNode) {
    return false;
  }
  const Internal::Units::Prefix* prefix = Internal::Units::Unit::GetPrefix(unitNode);
  const Internal::Units::Representative* representative =
      Internal::Units::Unit::GetRepresentative(unitNode);
  const char* prefixSymbol = prefix->symbol();
  const char* unitSymbol = representative->rootSymbols().mainAlias();
  size_t prefixLength = strlen(prefixSymbol);
  size_t unitLength = strlen(unitSymbol);
  if (prefixLength + unitLength >= bufferSize) {
    return false;
  }
  memcpy(buffer, prefixSymbol, prefixLength);
  memcpy(buffer + prefixLength, unitSymbol, unitLength);
  buffer[prefixLength + unitLength] = '\0';
  return true;
}

}  // namespace

void AdditionalResultsController::openAdditionalResults(
    AdditionalResultsType type, const UserExpression& input,
    const UserExpression& exactOutput, const UserExpression& approximateOutput,
    const Preferences::CalculationPreferences calculationPreferences) {
  // Head controller
  /* TODO: Refactor to avoid writing an if for each parent * child. */
  ExpressionsListController* mainController = nullptr;
  if (type.complex || type.unit || type.vector || type.matrix ||
      type.directTrigonometry || type.inverseTrigonometry || type.function) {
    m_unionController.~UnionController();
    mainController = m_unionController.listController();
    if (type.complex) {
      new (&m_unionController)
          ComplexListController(m_editExpressionController);
    } else if (type.directTrigonometry || type.inverseTrigonometry) {
      new (&m_unionController)
          TrigonometryListController(m_editExpressionController);
      m_unionController.m_trigonometryController.setTrigonometryType(
          type.directTrigonometry);
    } else if (type.unit) {
      new (&m_unionController) UnitListController(m_editExpressionController);
    } else if (type.vector) {
      new (&m_unionController) VectorListController(m_editExpressionController);
    } else if (type.matrix) {
      new (&m_unionController) MatrixListController(m_editExpressionController);
    } else {
      assert(type.function);
      new (&m_unionController)
          FunctionListController(m_editExpressionController);
    }
  } else if (type.scientificNotation) {
    mainController = &m_scientificNotationListController;
  }
  computeResults(&mainController, input, exactOutput, approximateOutput,
                 calculationPreferences);

  // Tail controller
  ExpressionsListController* tailController = nullptr;
  if (type.integer) {
    tailController = &m_integerController;
  } else if (type.rational) {
    tailController = &m_rationalController;
  }
  computeResults(&tailController, input, exactOutput, approximateOutput,
                 calculationPreferences);

  if (tailController) {
    if (mainController) {
      static_cast<ChainedExpressionsListController*>(mainController)
          ->setTail(
              static_cast<ChainableExpressionsListController*>(tailController));
    } else {
      mainController = tailController;
      tailController = nullptr;
    }
  }
  bool canConvert = false;
  double conversionValue = 0.0;
  char conversionUnit[16] = {};
  if (type.convert && !approximateOutput.isNonReal() &&
      !approximateOutput.isBoolean() && !approximateOutput.isMatrix() &&
      !approximateOutput.isPoint() &&
      GetSimpleUnitSymbol(approximateOutput, App::app()->localContext(),
                          conversionUnit, sizeof(conversionUnit)) &&
      (!approximateOutput.hasUnit() ||
       Converter::ConverterController::supportsUnitSymbol(conversionUnit))) {
    bool hasUnit = approximateOutput.hasUnit();
    conversionValue = approximateOutput.approximateToRealScalar<double>(
        UserParameters{.complexFormat = calculationPreferences.complexFormat,
                       .angleUnit = calculationPreferences.angleUnit,
                       .context = App::app()->localContext()},
        ApproximationPolicy{.optimize = false}, hasUnit);
    canConvert = std::isfinite(conversionValue);
  }
  if (mainController && mainController->numberOfRows() == 0) {
    mainController = nullptr;
  }
  if (canConvert) {
    if (mainController) {
      mainController->setConvertValue(conversionValue, conversionUnit);
      App::app()->displayModalViewController(
          mainController, 0.f, 0.f, Escher::Metric::PopUpMarginsNoBottom);
    } else {
      m_menuController.setOptions(conversionValue, conversionUnit);
      App::app()->displayModalViewController(
          &m_menuController, 0.f, 0.f, Escher::Metric::PopUpMarginsNoBottom);
    }
  } else if (mainController) {
    App::app()->displayModalViewController(
        mainController, 0.f, 0.f, Escher::Metric::PopUpMarginsNoBottom);
  }
}

void AdditionalResultsController::computeResults(
    ExpressionsListController** expressionsListController,
    const UserExpression& input, const UserExpression& exactOutput,
    const UserExpression& approximateOutput,
    Preferences::CalculationPreferences calculationPreferences) {
  if (*expressionsListController == nullptr) {
    return;
  }
  assert(!AdditionalResultsType::ForbidAdditionalResults(input, exactOutput,
                                                         approximateOutput));
  CircuitBreakerCheckpoint checkpoint(
      Ion::CircuitBreaker::CheckpointType::Back);
  if (CircuitBreakerRun(checkpoint)) {
    (*expressionsListController)->tidy();
    /* TODO: The complex format will be updated multiple times during the
     * computation of additional results if the expressions contain complex
     * number. It should maybe be updated once and for all now. */
    (*expressionsListController)
        ->setCalculationPreferences(calculationPreferences);
    (*expressionsListController)
        ->computeAdditionalResults(input, exactOutput, approximateOutput);
  } else {
    (*expressionsListController)->tidy();
    *expressionsListController = nullptr;
  }
}

}  // namespace Calculation
