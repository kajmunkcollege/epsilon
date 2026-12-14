#include "app.h"

#include <apps/i18n.h>
#include <apps/icons/converter_icon.h>

namespace Converter {

I18n::Message App::Descriptor::name() const {
  return I18n::Message::ConverterApp;
}

I18n::Message App::Descriptor::upperName() const {
  return I18n::Message::ConverterAppCapital;
}

Escher::ThemedImage App::Descriptor::icon() const {
  return *ImageStore::ConverterIcon;
}

App* App::Snapshot::unpack(Escher::Container* container) {
  return new (container->currentAppBuffer()) App(this);
}

const App::Descriptor* App::Snapshot::descriptor() const {
  constexpr static Descriptor s_descriptor;
  return &s_descriptor;
}

void App::Snapshot::reset() {
  m_initialValue = 1.0;
  m_hasInitialValue = false;
  m_initialUnitSymbol[0] = '\0';
  m_returnAppSnapshot = nullptr;
}

App::App(Snapshot* snapshot)
    : Escher::App(snapshot, &m_stackViewController),
      m_converterController(snapshot->hasInitialValue()
                                ? snapshot->initialValue()
                                : 1.0,
                            snapshot->hasInitialUnit()
                                ? snapshot->initialUnitSymbol()
                                : nullptr),
      m_pickerController(&m_converterController),
      m_stackViewController(
          &m_modalViewController, &m_converterController,
          Escher::StackViewController::Style::GrayGradation) {
  m_converterController.setPickerController(&m_pickerController);
}

}  // namespace Converter
