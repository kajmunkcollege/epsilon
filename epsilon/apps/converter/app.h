#pragma once

#include <escher/app.h>
#include <escher/stack_view_controller.h>

#include <assert.h>

#include "converter_controller.h"

namespace Converter {

class App : public Escher::App {
 public:
  class Descriptor : public Escher::App::Descriptor {
   public:
    I18n::Message name() const override;
    I18n::Message upperName() const override;
    Escher::ThemedImage icon() const override;
  };

  class Snapshot : public Escher::App::Snapshot {
   public:
    App* unpack(Escher::Container* container) override;
    const Descriptor* descriptor() const override;
    void reset() override;
    void setInitialValue(double value) {
      m_initialValue = value;
      m_hasInitialValue = true;
    }
    double initialValue() const { return m_initialValue; }
    bool hasInitialValue() const { return m_hasInitialValue; }

   private:
    double m_initialValue = 1.0;
    bool m_hasInitialValue = false;
  };

  static App* app() { return static_cast<App*>(Escher::App::app()); }
  int numberOfTimers() override { return 1; }
  Escher::Timer* timerAtIndex(int i) override {
    assert(i == 0);
    return &m_converterController;
  }
  Snapshot* snapshot() {
    return static_cast<Snapshot*>(Escher::App::snapshot());
  }

 private:
  App(Snapshot* snapshot);

  ConverterController m_converterController;
  PickerController m_pickerController;
  Escher::StackViewController::Default m_stackViewController;
};

}  // namespace Converter
