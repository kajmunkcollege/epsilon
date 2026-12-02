#include <escher/clipboard.h>
#include <escher/text_field.h>
#include <ion/clipboard.h>
#include <omg/utf8_decoder.h>
#include <poincare/layout.h>
#include <poincare/src/layout/k_tree.h>
#include <poincare/src/memory/tree.h>
#include <poincare/symbol_context.h>
#include <poincare/user_expression.h>

#include <algorithm>
#include <string.h>

namespace Escher {

Clipboard* Clipboard::SharedClipboard() {
  static Clipboard s_clipboard;
  return &s_clipboard;
}

void Clipboard::storeText(const char* text, int length) {
  int maxSize = TextField::MaxBufferSize();
  if (length == -1 || length + 1 > maxSize) {
    // Make sure the text isn't truncated in the middle of a code point.
    length = std::min(maxSize - 1, static_cast<int>(strlen(text)));
    /* length can't be greater than strlen(storedText) to prevent any out of
     * array bound access. */
    assert(  // to trigger fuzzer
        length == 0 ||
        UTF8Decoder::IsTheEndOfACodePoint(&text[length - 1], text));
    while (length > 0 &&
           !UTF8Decoder::IsTheEndOfACodePoint(&text[length - 1], text)) {
      length--;
    }
  }
  assert(length >= 0);
  assert(length == 0 ||
         UTF8Decoder::IsTheEndOfACodePoint(&text[length - 1], text));
  strlcpy(m_textBuffer, text, length + 1);
  addHistoryItem(m_textBuffer);
  Ion::Clipboard::write(m_textBuffer);
  m_bufferState = TreeOutdated;
}

void Clipboard::storeLayout(const Poincare::Layout& layout) {
  assert(!layout.isForbiddenForCopy());
  int size = layout.tree()->treeSize();
  if (size >= k_bufferSize) {
    return;
  }
  memcpy(m_treeBuffer, layout.tree(), size);
  m_bufferState = TextOutdated;
  updateTextFromTree();
  addHistoryItem(m_textBuffer, m_treeBuffer, size);
#if !PLATFORM_DEVICE
  // Serialize in case we need it outside epsilon
  Ion::Clipboard::write(m_textBuffer);
  m_bufferState = Updated;
#endif
}

const char* Clipboard::storedText() {
  const char* systemText = Ion::Clipboard::read();
  if (systemText) {
    addHistoryItem(systemText);
    return systemText;
  }

  if (m_bufferState == TextOutdated) {
    updateTextFromTree();
  }
  return m_textBuffer;
}

Poincare::Layout Clipboard::storedLayout() {
  const char* systemText = Ion::Clipboard::read();
  if (systemText) {
    addHistoryItem(systemText);
    // TODO: Is it needed to use an expression here ? why not layout directly ?
    Poincare::Layout rawLayout = Poincare::Layout::Parse(systemText);
    if (rawLayout.isUninitialized()) {
      return rawLayout;
    }
    Poincare::Layout layoutOfExpr =
        Poincare::UserExpression::Parse(
            rawLayout, Poincare::EmptySymbolContext{}, {.preserveInput = true})
            .createLayout(Poincare::Preferences::PrintFloatMode::Decimal,
                          Poincare::PrintFloat::k_maxNumberOfSignificantDigits);
    return layoutOfExpr.isUninitialized() ? rawLayout : layoutOfExpr;
  }
  if (m_bufferState == TreeOutdated) {
    updateTreeFromText();
  }
  return privateStoredLayout();
}

void Clipboard::reset() {
  strlcpy(m_textBuffer, "", 1);
  storeEmptyTree();
  m_historyCount = 0;
  memset(m_historyTreeSizes, 0, sizeof(m_historyTreeSizes));
  m_bufferState = Updated;
  /* As we do not want to empty the user's computer's clipboard when entering
   * exam mode, we do not reset Ion::Clipboard. */
}
void Clipboard::storeEmptyTree() {
  const Poincare::Internal::Tree* emptyRack = Poincare::Internal::KRackL();
  memcpy(m_treeBuffer, emptyRack, emptyRack->treeSize());
}

const char* Clipboard::historyTextAtIndex(int index) const {
  assert(0 <= index && index < m_historyCount);
  return m_history[index];
}

Poincare::Layout Clipboard::historyLayoutAtIndex(int index) const {
  assert(0 <= index && index < m_historyCount);
  if (m_historyTreeSizes[index] > 0) {
    return Poincare::Layout::Builder(
        reinterpret_cast<const Poincare::Internal::Tree*>(
            m_historyTrees[index]));
  }

  Poincare::Layout rawLayout = Poincare::Layout::Parse(m_history[index]);
  if (rawLayout.isUninitialized()) {
    return rawLayout;
  }
  Poincare::Layout layoutOfExpression =
      Poincare::UserExpression::Parse(
          rawLayout, Poincare::EmptySymbolContext{}, {.preserveInput = true})
          .createLayout(
              Poincare::Preferences::PrintFloatMode::Decimal,
              Poincare::PrintFloat::k_maxNumberOfSignificantDigits);
  return layoutOfExpression.isUninitialized() ? rawLayout : layoutOfExpression;
}

void Clipboard::restoreHistoryItem(int index) {
  assert(0 <= index && index < m_historyCount);
  char text[k_bufferSize];
  strlcpy(text, m_history[index], k_bufferSize);
  size_t treeSize = m_historyTreeSizes[index];
  char tree[k_bufferSize];
  if (treeSize > 0) {
    memcpy(tree, m_historyTrees[index], treeSize);
  }
  storeText(text);
  if (treeSize > 0) {
    memcpy(m_treeBuffer, tree, treeSize);
    m_bufferState = Updated;
    memcpy(m_historyTrees[0], tree, treeSize);
    m_historyTreeSizes[0] = treeSize;
  }
}

void Clipboard::addHistoryItem(const char* text, const char* layoutTree,
                               size_t layoutTreeSize) {
  if (text == nullptr || text[0] == 0) {
    return;
  }
  char item[k_bufferSize];
  int length = std::min(k_bufferSize - 1, static_cast<int>(strlen(text)));
  while (length > 0 &&
         !UTF8Decoder::IsTheEndOfACodePoint(&text[length - 1], text)) {
    length--;
  }
  if (length == 0) {
    return;
  }
  strlcpy(item, text, length + 1);
  if (layoutTree == nullptr || layoutTreeSize >= k_bufferSize) {
    layoutTreeSize = 0;
  }
  if (m_historyCount > 0 && strcmp(m_history[0], item) == 0) {
    if (layoutTreeSize > 0) {
      memcpy(m_historyTrees[0], layoutTree, layoutTreeSize);
      m_historyTreeSizes[0] = layoutTreeSize;
    }
    return;
  }
  int lastIndex = std::min(m_historyCount, k_maxNumberOfHistoryItems - 1);
  for (int i = lastIndex; i > 0; i--) {
    strlcpy(m_history[i], m_history[i - 1], k_bufferSize);
    m_historyTreeSizes[i] = m_historyTreeSizes[i - 1];
    if (m_historyTreeSizes[i] > 0) {
      memcpy(m_historyTrees[i], m_historyTrees[i - 1],
             m_historyTreeSizes[i]);
    }
  }
  strlcpy(m_history[0], item, k_bufferSize);
  m_historyTreeSizes[0] = layoutTreeSize;
  if (layoutTreeSize > 0) {
    memcpy(m_historyTrees[0], layoutTree, layoutTreeSize);
  }
  m_historyCount = std::min(m_historyCount + 1, k_maxNumberOfHistoryItems);
}

void Clipboard::updateTreeFromText() {
  Poincare::Layout layout = Poincare::Layout::Parse(m_textBuffer);
  if (layout.isUninitialized()) {
    storeEmptyTree();
  } else {
    int size = layout.tree()->treeSize();
    if (size < k_bufferSize) {
      memcpy(m_treeBuffer, layout.tree(), size);
    }
  }
  m_bufferState = Updated;
}

void Clipboard::updateTextFromTree() {
  privateStoredLayout().serialize(m_textBuffer);
  m_bufferState = Updated;
}

Poincare::Layout Clipboard::privateStoredLayout() const {
  // TODO: Assert that SharedTreeStack is initialized
  return Poincare::Layout::Builder(
      reinterpret_cast<const Poincare::Internal::Tree*>(m_treeBuffer));
}

}  // namespace Escher
