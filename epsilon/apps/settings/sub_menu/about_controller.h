#pragma once

#include <apps/shared/pop_up_controller.h>
#include <escher/buffer_text_view.h>
#include <escher/chevron_view.h>
#include <escher/menu_cell.h>
#include <escher/message_text_view.h>

#include "generic_sub_controller.h"
#include "storage_controller.h"

namespace Settings {

class AboutController : public GenericSubController {
 public:
  AboutController(Escher::Responder* parentResponder);
  bool handleEvent(Ion::Events::Event event) override;
  Escher::HighlightCell* reusableCell(int index, int type) override;
  KDCoordinate nonMemoizedRowHeight(int row) override;
  int typeAtRow(int row) const override;
  int reusableCellCount(int type) const override;
  void viewWillAppear() override;

  enum class CellType : uint8_t {
    DeviceName = 0,
    Version,
    SerialNumber,
    FCCID,
    Storage,
#if TERMS_OF_USE
    TermsOfUse,
#endif
    NumberOfCells
  };

  constexpr static int k_totalNumberOfCell =
      static_cast<int>(CellType::NumberOfCells);
  constexpr static int Row(CellType type) { return static_cast<int>(type); }

 private:
  const char* deviceName() const;
  // Cell types: the Storage row has a chevron to show it opens a sub menu
  constexpr static int k_defaultCellType = 0;
  constexpr static int k_chevronCellType = 1;
  Escher::MenuCell<Escher::MessageTextView, Escher::OneLineBufferTextView<>>
      m_cells[k_totalNumberOfCell];
  Escher::MenuCell<Escher::MessageTextView, Escher::OneLineBufferTextView<>,
                   Escher::ChevronView>
      m_storageCell;
#ifdef HARDWARE_CHECKUP
  Shared::MessagePopUpController m_hardwareCheckupPopUpController;
#endif
  Shared::MessagePopUpController m_hardwareTestPopUpController;
  // Sub menu opened from the Storage row
  StorageController m_storageController;
};

}  // namespace Settings