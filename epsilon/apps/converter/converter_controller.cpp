#include "converter_controller.h"

#include <apps/apps_container.h>
#include <apps/i18n.h>
#include <escher/clipboard.h>
#include <ion/clipboard.h>
#include <ion/display.h>
#include <poincare/preferences.h>
#include <poincare/print_float.h>

#include <algorithm>
#include <cmath>
#include <string.h>

#include "app.h"

using namespace Escher;
using namespace Poincare;

namespace Converter {

namespace {

struct Unit {
  const char* symbol;
  double scale;
  double offset;
};

struct UnitGroup {
  I18n::Message title;
  const Unit* units;
  int numberOfUnits;
  int defaultFrom;
  int defaultTo;
};

constexpr Unit k_lengthUnits[] = {
    {"nm", 1e-9, 0},
    {"μm", 1e-6, 0},
    {"mm", 0.001, 0},
    {"cm", 0.01, 0},
    {"m", 1, 0},
    {"km", 1000, 0},
    {"in", 0.0254, 0},
    {"ft", 0.3048, 0},
    {"yd", 0.9144, 0},
    {"mi", 1609.344, 0},
    {"nmi", 1852, 0},
    {"AU", 149597870700.0, 0},
    {"ly", 9460730472580800.0, 0},
    {"pc", 3.0856775814913673e16, 0}};
constexpr Unit k_massUnits[] = {
    {"ng", 1e-12, 0},
    {"μg", 1e-9, 0},
    {"mg", 1e-6, 0},
    {"g", 0.001, 0},
    {"kg", 1, 0},
    {"t", 1000, 0},
    {"st", 6.35029318, 0},
    {"oz", 0.028349523125, 0},
    {"lb", 0.45359237, 0},
    {"US ton", 907.18474, 0},
    {"UK ton", 1016.0469088, 0}};
constexpr Unit k_timeUnits[] = {
    {"ns", 1e-9, 0},
    {"μs", 1e-6, 0},
    {"ms", 0.001, 0},
    {"s", 1, 0},
    {"min", 60, 0},
    {"h", 3600, 0},
    {"day", 86400, 0},
    {"week", 604800, 0},
    {"yr", 31557600, 0},
    {"decade", 315576000, 0},
    {"century", 3155760000.0, 0}};
constexpr Unit k_areaUnits[] = {
    {"mm²", 1e-6, 0},
    {"cm²", 1e-4, 0},
    {"m²", 1, 0},
    {"km²", 1e6, 0},
    {"ha", 10000, 0},
    {"in²", 0.00064516, 0},
    {"ft²", 0.09290304, 0},
    {"yd²", 0.83612736, 0},
    {"acre", 4046.8564224, 0},
    {"mi²", 2589988.110336, 0}};
constexpr Unit k_volumeUnits[] = {
    {"μL", 1e-6, 0},
    {"mL", 0.001, 0},
    {"L", 1, 0},
    {"m^3", 1000, 0},
    {"in^3", 0.016387064, 0},
    {"ft^3", 28.316846592, 0},
    {"US tsp", 0.00492892159375, 0},
    {"US tbsp", 0.01478676478125, 0},
    {"US cup", 0.2365882365, 0},
    {"US pt", 0.473176473, 0},
    {"US qt", 0.946352946, 0},
    {"US gal", 3.785411784, 0},
    {"UK fl oz", 0.0284130625, 0},
    {"UK gal", 4.54609, 0}};
constexpr Unit k_temperatureUnits[] = {
    {"°C", 1, 273.15}, {"°F", 5.0 / 9.0, 255.3722222222222},
    {"K", 1, 0}};
constexpr Unit k_speedUnits[] = {
    {"m/s", 1, 0},
    {"km/h", 1.0 / 3.6, 0},
    {"mph", 0.44704, 0},
    {"kn", 0.5144444444444445, 0},
    {"ft/s", 0.3048, 0},
    {"ft/min", 0.00508, 0},
    {"km/s", 1000, 0}};
constexpr Unit k_pressureUnits[] = {
    {"Pa", 1, 0},
    {"kPa", 1000, 0},
    {"MPa", 1000000, 0},
    {"bar", 100000, 0},
    {"mbar", 100, 0},
    {"atm", 101325, 0},
    {"mmHg", 133.322387415, 0},
    {"Torr", 101325.0 / 760.0, 0},
    {"psi", 6894.757293168, 0},
    {"inHg", 3386.389, 0}};
constexpr Unit k_energyUnits[] = {
    {"J", 1, 0},
    {"kJ", 1000, 0},
    {"MJ", 1000000, 0},
    {"cal", 4.184, 0},
    {"kcal", 4184, 0},
    {"Wh", 3600, 0},
    {"kWh", 3600000, 0},
    {"eV", 1.602176634e-19, 0},
    {"erg", 1e-7, 0},
    {"BTU", 1055.05585262, 0}};
constexpr Unit k_powerUnits[] = {
    {"W", 1, 0},
    {"kW", 1000, 0},
    {"MW", 1000000, 0},
    {"hp", 745.6998715822702, 0},
    {"PS", 735.49875, 0},
    {"BTU/h", 0.29307107, 0}};
constexpr Unit k_angleUnits[] = {
    {"°", 0.017453292519943295, 0},
    {"rad", 1, 0},
    {"grad", 0.015707963267948967, 0},
    {"arcmin", 0.0002908882086657216, 0},
    {"arcsec", 4.84813681109536e-6, 0},
    {"turn", 6.283185307179586, 0}};

constexpr UnitGroup k_unitGroups[] = {
    {I18n::Message::ConvertLength, k_lengthUnits, 14, 4, 7},
    {I18n::Message::ConvertMass, k_massUnits, 11, 4, 8},
    {I18n::Message::ConvertTime, k_timeUnits, 11, 5, 4},
    {I18n::Message::ConvertArea, k_areaUnits, 10, 2, 6},
    {I18n::Message::ConvertVolume, k_volumeUnits, 14, 2, 11},
    {I18n::Message::ConvertTemperature, k_temperatureUnits, 3, 0, 1},
    {I18n::Message::ConvertSpeed, k_speedUnits, 7, 1, 2},
    {I18n::Message::ConvertPressure, k_pressureUnits, 10, 3, 8},
    {I18n::Message::ConvertEnergy, k_energyUnits, 10, 6, 2},
    {I18n::Message::ConvertPower, k_powerUnits, 6, 1, 3},
    {I18n::Message::ConvertAngle, k_angleUnits, 6, 0, 1}};

constexpr int k_numberOfUnitGroups =
    sizeof(k_unitGroups) / sizeof(k_unitGroups[0]);

const UnitGroup& UnitGroupAtIndex(int index) {
  assert(index >= 0 && index < k_numberOfUnitGroups);
  return k_unitGroups[index];
}

bool FindUnitBySymbol(const char* symbol, int* category, int* unit) {
  if (symbol == nullptr || symbol[0] == '\0') {
    return false;
  }
  for (int i = 0; i < k_numberOfUnitGroups; i++) {
    const UnitGroup& group = UnitGroupAtIndex(i);
    for (int j = 0; j < group.numberOfUnits; j++) {
      if (strcmp(group.units[j].symbol, symbol) == 0) {
        *category = i;
        *unit = j;
        return true;
      }
    }
  }
  return false;
}

}  // namespace

bool ConverterController::supportsUnitSymbol(const char* symbol) {
  int category;
  int unit;
  return FindUnitBySymbol(symbol, &category, &unit);
}

PickerController::PickerController(ConverterController* converterController)
    : SelectableListViewController(converterController),
      m_converterController(converterController),
      m_mode(PickerMode::Category),
      m_selectedRow(0) {
}

void PickerController::configure(PickerMode mode, int selectedRow) {
  m_mode = mode;
  m_selectedRow = selectedRow;
  m_selectableListView.resetSizeAndOffsetMemoization();
}

const char* PickerController::title() const {
  return I18n::translate(m_mode == PickerMode::Category
                             ? I18n::Message::ConvertCategories
                             : I18n::Message::ConvertUnits);
}

int PickerController::numberOfRows() const {
  return m_mode == PickerMode::Category
             ? k_numberOfUnitGroups
             : UnitGroupAtIndex(m_converterController->selectedCategory())
                   .numberOfUnits;
}

HighlightCell* PickerController::reusableCell(int index) {
  assert(index >= 0 && index < k_maxNumberOfCells);
  return &m_cells[index];
}

int PickerController::reusableCellCount() const {
  return k_maxNumberOfCells;
}

void PickerController::fillCellForRow(HighlightCell* cell, int row) {
  PickerCell* menuCell = static_cast<PickerCell*>(cell);
  if (m_mode == PickerMode::Category) {
    menuCell->label()->setText(
        I18n::translate(UnitGroupAtIndex(row).title));
  } else {
    const UnitGroup& group =
        UnitGroupAtIndex(m_converterController->selectedCategory());
    menuCell->label()->setText(group.units[row].symbol);
  }
}

void PickerController::viewWillAppear() {
  m_selectableListView.reloadData();
  selectRow(std::min(m_selectedRow, numberOfRows() - 1));
  ViewController::viewWillAppear();
}

bool PickerController::handleEvent(Ion::Events::Event event) {
  if (event == Ion::Events::OK || event == Ion::Events::EXE) {
    m_converterController->pickerDidSelect(m_mode, selectedRow());
    m_converterController->closePicker();
    return true;
  }
  return false;
}

ConverterController::ConverterController(double initialValue,
                                           const char* initialUnitSymbol)
    : Shared::FloatParameterController<double>(nullptr),
      Escher::Timer(1500 / Escher::Timer::TickDuration),
      m_value(initialValue),
      m_category(1),
      m_fromUnit(0),
      m_toUnit(0),
      m_pickerController(nullptr),
      m_resultIsValid(false),
      m_copyFeedbackActive(false),
      m_resultBuffer{},
      m_copyBuffer{} {
  const UnitGroup& defaultGroup = UnitGroupAtIndex(m_category);
  m_fromUnit = defaultGroup.defaultFrom;
  m_toUnit = defaultGroup.defaultTo;
  m_valueCell.setParentResponder(&m_selectableListView);
  m_valueCell.setDelegate(this);
  m_okButton.setMessage(I18n::Message::Copy);
  int initialCategory;
  int initialUnit;
  if (FindUnitBySymbol(initialUnitSymbol, &initialCategory, &initialUnit)) {
    m_category = initialCategory;
    m_fromUnit = initialUnit;
    m_toUnit = UnitGroupAtIndex(m_category).defaultTo;
    const Unit& from = UnitGroupAtIndex(m_category).units[m_fromUnit];
    // initialValue is in SI base units. Restore the selected source unit.
    m_value = (initialValue - from.offset) / from.scale;
  }
  updateResult();
}

const char* ConverterController::title() const {
  return I18n::translate(I18n::Message::ConverterApp);
}

int ConverterController::numberOfRows() const { return 6; }

int ConverterController::typeAtRow(int row) const {
  switch (row) {
    case 0:
      return k_parameterCellType;
    case 1:
    case 2:
    case 3:
      return k_choiceCellType;
    case 4:
      return k_resultCellType;
    default:
      assert(row == 5);
      return k_buttonCellType;
  }
}

void ConverterController::fillCellForRow(HighlightCell* cell, int row) {
  int type = typeAtRow(row);
  if (type == k_buttonCellType) {
    return;
  }
  if (type == k_parameterCellType) {
    m_valueCell.label()->setMessage(I18n::Message::ConvertValue);
    return Shared::FloatParameterController<double>::fillCellForRow(cell, row);
  }
  if (type == k_choiceCellType) {
    ChoiceCell* myCell = static_cast<ChoiceCell*>(cell);
    if (row == 1) {
      myCell->label()->setMessage(I18n::Message::ConvertCategory);
      myCell->subLabel()->setText(
          I18n::translate(UnitGroupAtIndex(m_category).title));
    } else if (row == 2) {
      myCell->label()->setMessage(I18n::Message::ConvertFrom);
      myCell->subLabel()->setText(
          UnitGroupAtIndex(m_category).units[m_fromUnit].symbol);
    } else {
      assert(row == 3);
      myCell->label()->setMessage(I18n::Message::ConvertTo);
      myCell->subLabel()->setText(
          UnitGroupAtIndex(m_category).units[m_toUnit].symbol);
    }
    return;
  }
  assert(type == k_resultCellType);
  ResultCell* resultCell = static_cast<ResultCell*>(cell);
  resultCell->label()->setMessage(I18n::Message::ConvertResult);
  resultCell->subLabel()->setText(m_resultBuffer);
}

KDCoordinate ConverterController::nonMemoizedRowHeight(int row) {
  int type = typeAtRow(row);
  if (type == k_parameterCellType) {
    return protectedNonMemoizedRowHeight(&m_valueCell, row);
  }
  if (type == k_choiceCellType) {
    return protectedNonMemoizedRowHeight(&m_choiceCells[row - 1], row);
  }
  if (type == k_resultCellType) {
    return protectedNonMemoizedRowHeight(&m_resultCell, row);
  }
  assert(type == k_buttonCellType);
  return m_okButton.minimalSizeForOptimalDisplay().height();
}

int ConverterController::reusableParameterCellCount(int type) const {
  if (type == k_parameterCellType) {
    return 1;
  }
  if (type == k_choiceCellType) {
    return 3;
  }
  assert(type == k_resultCellType);
  return 1;
}

HighlightCell* ConverterController::reusableParameterCell(int index, int type) {
  if (type == k_parameterCellType) {
    assert(index == 0);
    return &m_valueCell;
  }
  if (type == k_choiceCellType) {
    assert(index >= 0 && index < 3);
    return &m_choiceCells[index];
  }
  assert(type == k_resultCellType && index == 0);
  return &m_resultCell;
}

TextField* ConverterController::textFieldOfCellAtIndex(HighlightCell* cell,
                                                        int index) {
  assert(typeAtRow(index) == k_parameterCellType);
  return static_cast<ValueCell*>(cell)->textField();
}

double ConverterController::parameterAtIndex(int index) { return m_value; }

bool ConverterController::setParameterAtIndex(int parameterIndex,
                                              double value) {
  m_value = value;
  updateResult();
  return true;
}

bool ConverterController::handleEvent(Ion::Events::Event event) {
  if (event == Ion::Events::Back && stackController()->depth() == 1) {
    Escher::App::Snapshot* returnSnapshot =
        App::app()->snapshot()->returnAppSnapshot();
    if (returnSnapshot) {
      AppsContainer::sharedAppsContainer()->switchToBuiltinApp(returnSnapshot);
      return true;
    }
    return false;
  }
  if (event == Ion::Events::OK || event == Ion::Events::EXE) {
    switch (selectedRow()) {
      case 1:
        openPicker(PickerMode::Category);
        return true;
      case 2:
        openPicker(PickerMode::From);
        return true;
      case 3:
        openPicker(PickerMode::To);
        return true;
      case 4:
        updateResult();
        return true;
    }
  }
  return Shared::FloatParameterController<double>::handleEvent(event);
}

void ConverterController::viewWillAppear() {
  ListWithTopAndBottomController::viewWillAppear();
  updateResult();
}

void ConverterController::openPicker(PickerMode mode) {
  assert(m_pickerController);
  int selected = mode == PickerMode::Category
                     ? m_category
                     : mode == PickerMode::From ? m_fromUnit : m_toUnit;
  m_pickerController->configure(mode, selected);
  stackController()->push(m_pickerController);
}

void ConverterController::pickerDidSelect(PickerMode mode, int row) {
  if (mode == PickerMode::Category) {
    m_category = row;
    const UnitGroup& group = UnitGroupAtIndex(m_category);
    m_fromUnit = group.defaultFrom;
    m_toUnit = group.defaultTo;
  } else if (mode == PickerMode::From) {
    m_fromUnit = row;
  } else {
    m_toUnit = row;
  }
  reloadChoices();
  updateResult();
}

void ConverterController::reloadChoices() {
  m_selectableListView.reloadCell(1);
  m_selectableListView.reloadCell(2);
  m_selectableListView.reloadCell(3);
  m_selectableListView.reloadCell(4);
}

void ConverterController::updateResult() {
  const UnitGroup& group = UnitGroupAtIndex(m_category);
  const Unit& from = group.units[m_fromUnit];
  const Unit& to = group.units[m_toUnit];
  double baseValue = m_value * from.scale + from.offset;
  double result = (baseValue - to.offset) / to.scale;
  m_resultIsValid = std::isfinite(result);
  if (!m_resultIsValid) {
    m_resultBuffer[0] = 0;
    m_copyBuffer[0] = 0;
    m_resultCell.subLabel()->setText("Undefined");
    return;
  }

  char number[PrintFloat::k_maxFloatCharSize];
  PrintFloat::ConvertFloatToText<double>(
      result, number, sizeof(number),
      Ion::Display::Width / KDFont::GlyphWidth(KDFont::Size::Small), 10,
      Preferences::PrintFloatMode::Decimal,
      PrintFloat::DecimalModeThreshold::None);
  char* copyCursor = m_copyBuffer;
  char* copyEnd = m_copyBuffer + sizeof(m_copyBuffer) - 1;
  const char* numberCursor = number;
  while (copyCursor < copyEnd && *numberCursor) {
    *copyCursor++ = *numberCursor++;
  }
  *copyCursor = '\0';

  char* resultCursor = m_resultBuffer;
  char* resultEnd = m_resultBuffer + sizeof(m_resultBuffer) - 1;
  numberCursor = number;
  while (resultCursor < resultEnd && *numberCursor) {
    *resultCursor++ = *numberCursor++;
  }
  if (resultCursor < resultEnd) {
    *resultCursor++ = ' ';
  }
  const char* unitCursor = to.symbol;
  while (resultCursor < resultEnd && *unitCursor) {
    *resultCursor++ = *unitCursor++;
  }
  *resultCursor = '\0';
  m_resultCell.subLabel()->setText(m_resultBuffer);
}

void ConverterController::buttonAction() {
  if (!m_resultIsValid) {
    return;
  }
  Escher::Clipboard::SharedClipboard()->storeText(m_copyBuffer);
  Ion::Clipboard::sendBufferToSystemClipboard();
  m_copyFeedbackActive = true;
  m_okButton.setMessage(I18n::Message::ConvertCopied);
  reset();
}

bool ConverterController::fire() {
  if (!m_copyFeedbackActive) {
    return false;
  }
  m_copyFeedbackActive = false;
  m_okButton.setMessage(I18n::Message::Copy);
  return true;
}

}  // namespace Converter
