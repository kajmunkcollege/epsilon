#pragma once

#include <apps/i18n.h>
#include <apps/shared/float_parameter_controller.h>
#include <escher/buffer_text_view.h>
#include <escher/menu_cell.h>
#include <escher/menu_cell_with_editable_text.h>
#include <escher/message_text_view.h>
#include <escher/selectable_list_view_controller.h>
#include <escher/timer.h>

namespace Converter {

enum class PickerMode : uint8_t { Category, From, To };

class ConverterController;

class PickerController
    : public Escher::SelectableListViewController<Escher::SimpleListViewDataSource> {
 public:
  explicit PickerController(ConverterController* converterController);
  void configure(PickerMode mode, int selectedRow);
  const char* title() const override;
  int numberOfRows() const override;
  Escher::HighlightCell* reusableCell(int index) override;
  int reusableCellCount() const override;
  void fillCellForRow(Escher::HighlightCell* cell, int row) override;
  bool handleEvent(Ion::Events::Event event) override;
  void viewWillAppear() override;

 private:
  constexpr static int k_maxNumberOfCells = 14;
  ConverterController* m_converterController;
  using PickerCell =
      Escher::MenuCell<Escher::OneLineBufferTextView<KDFont::Size::Small>>;
  PickerCell m_cells[k_maxNumberOfCells];
  PickerMode m_mode;
  int m_selectedRow;
};

class ConverterController : public Shared::FloatParameterController<double>,
                            public Escher::Timer {
 public:
  explicit ConverterController(double initialValue,
                               const char* initialUnitSymbol = nullptr);
  static bool supportsUnitSymbol(const char* symbol);
  void setPickerController(PickerController* pickerController) {
    m_pickerController = pickerController;
  }
  const char* title() const override;
  Escher::ViewController::TitlesDisplay titlesDisplay() const override {
    return Escher::ViewController::TitlesDisplay::NeverDisplayOwnTitle;
  }
  bool handleEvent(Ion::Events::Event event) override;
  void viewWillAppear() override;

  void pickerDidSelect(PickerMode mode, int row);
  void closePicker() { stackController()->pop(); }
  int selectedCategory() const { return m_category; }

 protected:
  int numberOfRows() const override;
  int typeAtRow(int row) const override;
  void fillCellForRow(Escher::HighlightCell* cell, int row) override;
  KDCoordinate nonMemoizedRowHeight(int row) override;
  void buttonAction() override;

 private:
  using ValueCell =
      Escher::MenuCellWithEditableText<Escher::MessageTextView,
                                       Escher::MessageTextView>;
  using ChoiceCell =
      Escher::MenuCell<
          Escher::MessageTextView,
          Escher::OneLineBufferTextView<KDFont::Size::Small>>;
  using ResultCell =
      Escher::MenuCell<Escher::MessageTextView,
                       Escher::OneLineBufferTextView<KDFont::Size::Small>>;

  constexpr static int k_choiceCellType = 2;
  constexpr static int k_resultCellType = 3;

  int reusableParameterCellCount(int type) const override;
  Escher::HighlightCell* reusableParameterCell(int index,
                                               int type) override;
  Escher::TextField* textFieldOfCellAtIndex(Escher::HighlightCell* cell,
                                            int index) override;
  double parameterAtIndex(int index) override;
  bool setParameterAtIndex(int parameterIndex, double value) override;

  void openPicker(PickerMode mode);
  void updateResult();
  void reloadChoices();
  bool fire() override;

  double m_value;
  int m_category;
  int m_fromUnit;
  int m_toUnit;
  PickerController* m_pickerController;
  ValueCell m_valueCell;
  ChoiceCell m_choiceCells[3];
  ResultCell m_resultCell;
  bool m_resultIsValid;
  bool m_copyFeedbackActive;
  char m_resultBuffer[64];
  char m_copyBuffer[64];
};

}  // namespace Converter
