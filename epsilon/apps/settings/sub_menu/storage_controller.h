#pragma once

#include <apps/i18n.h>
#include <escher/buffer_text_view.h>
#include <escher/menu_cell.h>
#include <escher/message_text_view.h>
#include <stdint.h>

#include "generic_sub_controller.h"

namespace Settings {

/* Sub menu of "About": shows how much of the calculator memory and of the
 * flash reserved for the external apps is in use.
 *
 * The usage is read by static functions that return plain numbers (Usage), so
 * that another view (a percentage bar for instance) can reuse them without
 * having to parse the text shown in the cells. */
class StorageController : public GenericSubController {
 public:
  struct Usage {
    uint32_t usedBytes;
    uint32_t totalBytes;
    // From 0 to 100. 0 when the total is unknown (totalBytes == 0).
    int percentUsed() const;
  };

  enum class RowType : uint8_t { Memory = 0, Flash, NumberOfRows };
  constexpr static int k_numberOfRows = static_cast<int>(RowType::NumberOfRows);
  constexpr static int Row(RowType type) { return static_cast<int>(type); }

  // Calculator data (scripts, functions...)
  static Usage ReadMemoryUsage();
  /* Flash memory: installed software (firmware) + installed external apps,
   * over the total size of the flash. */
  static Usage ReadFlashUsage();

  StorageController(Escher::Responder* parentResponder);
  const char* title() const override;
  void viewWillAppear() override;
  int numberOfRows() const override { return k_numberOfRows; }
  Escher::HighlightCell* reusableCell(int index, int type) override;
  KDCoordinate nonMemoizedRowHeight(int row) override;
  void fillCellForRow(Escher::HighlightCell* cell, int row) override;

 private:
  // "1234567/1234567 KB" plus the terminating null character
  constexpr static int k_textSize = 20;
  using Cell = Escher::MenuCell<Escher::MessageTextView,
                                Escher::OneLineBufferTextView<>>;

  char m_texts[k_numberOfRows][k_textSize];
  Cell m_cells[k_numberOfRows];
};

}  // namespace Settings