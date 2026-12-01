#include "storage_controller.h"

#include <assert.h>
#include <ion/external_apps.h>
#include <ion/storage/file_system.h>

using namespace Escher;

namespace Settings {

int StorageController::Usage::percentUsed() const {
  if (totalBytes == 0) {
    return 0;
  }
  uint64_t percent = (static_cast<uint64_t>(usedBytes) * 100) / totalBytes;
  return percent > 100 ? 100 : static_cast<int>(percent);
}

StorageController::Usage StorageController::ReadMemoryUsage() {
  uint32_t totalBytes =
      static_cast<uint32_t>(Ion::Storage::FileSystem::k_totalSize);
  uint32_t availableBytes = static_cast<uint32_t>(
      Ion::Storage::FileSystem::sharedFileSystem->availableSize());
  uint32_t usedBytes =
      availableBytes < totalBytes ? totalBytes - availableBytes : 0;
  return {usedBytes, totalBytes};
}

StorageController::Usage StorageController::ReadFlashUsage() {
  uint32_t usedBytes = 0;
  uint32_t totalBytes = 0;
  Ion::ExternalApps::flashUsage(&usedBytes, &totalBytes);
  return {usedBytes, totalBytes};
}

static char* AppendNumber(char* position, uint32_t value) {
  if (value >= 10) {
    position = AppendNumber(position, value / 10);
  }
  *position = static_cast<char>('0' + value % 10);
  return position + 1;
}

/* Writes "used/total KB" in the buffer. The sizes are rounded to the nearest
 * KB. When the total is unknown (0), "N/A" is written instead of a misleading
 * "0/0 KB". */
static void WriteUsage(char* buffer, StorageController::Usage usage) {
  if (usage.totalBytes == 0) {
    buffer[0] = 'N';
    buffer[1] = '/';
    buffer[2] = 'A';
    buffer[3] = '\0';
    return;
  }
  constexpr uint64_t k_bytesPerKB = 1024;
  char* position = buffer;
  position = AppendNumber(
      position,
      static_cast<uint32_t>((usage.usedBytes + k_bytesPerKB / 2) / k_bytesPerKB));
  *position++ = '/';
  position = AppendNumber(
      position,
      static_cast<uint32_t>((usage.totalBytes + k_bytesPerKB / 2) / k_bytesPerKB));
  *position++ = ' ';
  *position++ = 'K';
  *position++ = 'B';
  *position = '\0';
}

StorageController::StorageController(Responder* parentResponder)
    : GenericSubController(parentResponder) {
  for (int i = 0; i < k_numberOfRows; i++) {
    m_texts[i][0] = '\0';
  }
}

const char* StorageController::title() const {
  return I18n::translate(I18n::Message::SettingsStorageMenu);
}

void StorageController::viewWillAppear() {
  WriteUsage(m_texts[Row(RowType::Memory)], ReadMemoryUsage());
  WriteUsage(m_texts[Row(RowType::Flash)], ReadFlashUsage());
  GenericSubController::viewWillAppear();
}

HighlightCell* StorageController::reusableCell(int index, int type) {
  assert(type == 0);
  assert(index >= 0 && index < k_numberOfRows);
  return &m_cells[index];
}

KDCoordinate StorageController::nonMemoizedRowHeight(int row) {
  Cell tempCell;
  return protectedNonMemoizedRowHeight(&tempCell, row);
}

void StorageController::fillCellForRow(HighlightCell* cell, int row) {
  assert(row >= 0 && row < k_numberOfRows);
  constexpr I18n::Message k_labels[k_numberOfRows] = {
      I18n::Message::SettingsStorageUsage,
      I18n::Message::SettingsExternalAppsUsage};
  Cell* myCell = static_cast<Cell*>(cell);
  myCell->label()->setMessage(k_labels[row]);
  myCell->subLabel()->setText(m_texts[row]);
}

}  // namespace Settings