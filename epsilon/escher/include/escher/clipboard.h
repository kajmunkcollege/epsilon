#pragma once

#include <escher/text_field.h>
#include <poincare/layout.h>

namespace Escher {

class Clipboard {
 public:
  static Clipboard* SharedClipboard();
  void storeText(const char* text, int length = -1);
  void storeLayout(const Poincare::Layout& layout);
  const char* storedText();
  Poincare::Layout storedLayout();
  void reset();
  constexpr static int k_bufferSize = TextField::MaxBufferSize();
  constexpr static int k_maxNumberOfHistoryItems = 8;
  int historyCount() const { return m_historyCount; }
  const char* historyTextAtIndex(int index) const;
  Poincare::Layout historyLayoutAtIndex(int index) const;
  void restoreHistoryItem(int index);

 protected:
  Clipboard() { reset(); }
  void updateTreeFromText();
  void updateTextFromTree();
  Poincare::Layout privateStoredLayout() const;

  /* TODO store either text or layout in an union and convert as needed ? */
  char m_textBuffer[k_bufferSize];
  char m_treeBuffer[k_bufferSize];

  enum BufferState {
    TextOutdated,
    TreeOutdated,
    Updated,
  };

  BufferState bufferState() { return m_bufferState; }

 private:
  void storeEmptyTree();
  void addHistoryItem(const char* text, const char* layoutTree = nullptr,
                      size_t layoutTreeSize = 0);
  char m_history[k_maxNumberOfHistoryItems][k_bufferSize] = {};
  size_t m_historyTreeSizes[k_maxNumberOfHistoryItems] = {};
  alignas(4) char
      m_historyTrees[k_maxNumberOfHistoryItems][k_bufferSize] = {};
  int m_historyCount = 0;
  BufferState m_bufferState = Updated;
};

}  // namespace Escher
