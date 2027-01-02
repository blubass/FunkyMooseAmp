#include "../Source/PluginEditor.h"
#include <iostream>
#include <CoreFoundation/CoreFoundation.h>

namespace {
int failures = 0;
void check(bool ok, const char *description) {
  std::cout << (ok ? "PASS " : "FAIL ") << description << '\n';
  failures += ok ? 0 : 1;
}
template <typename Ready> void serviceUntil(Ready ready) {
  const auto deadline = juce::Time::getMillisecondCounterHiRes() + 1000.0;
  while (!ready() && juce::Time::getMillisecondCounterHiRes() < deadline) {
    CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.01, false);
    juce::Timer::callPendingTimersSynchronously();
    // A CF run-loop call may return before its maximum duration. Let JUCE's
    // timer thread become due; the unchanged state assertions below still fail
    // if the UI does not settle within the bounded deadline.
    if (!ready()) juce::Thread::sleep(1);
  }
}
void collect(juce::Component &root, std::vector<juce::Slider *> &sliders,
             std::vector<juce::Button *> &buttons) {
  for (auto *child : root.getChildren()) {
    if (auto *s = dynamic_cast<juce::Slider *>(child)) sliders.push_back(s);
    if (auto *b = dynamic_cast<juce::Button *>(child)) buttons.push_back(b);
    collect(*child, sliders, buttons);
  }
}
void capture(juce::Component &editor, const juce::File &file) {
  juce::PNGImageFormat png;
  auto stream = file.createOutputStream();
  if (stream != nullptr) {
    stream->setPosition(0);
    stream->truncate();
  }
  check(stream != nullptr && png.writeImageToStream(
        editor.createComponentSnapshot(editor.getLocalBounds()), *stream),
        "Actual editor snapshot rendered");
}
}

int main(int argc, char **argv) {
  juce::ScopedJuceInitialiser_GUI gui;
  {
    FunkyMooseLookAndFeel finish;
    juce::Slider knob;
    juce::Image image(juce::Image::ARGB, 124, 124, true);
    juce::Graphics g(image);
    finish.drawRotarySlider(g, 0, 0, 124, 124, 0.0f, 0.0f, 1.0f, knob);
    check(image.getPixelAt(48, 48).getBrightness() > 0.15f,
          "Metal knob face remains opaque after translucent well drawing");
  }
  const auto output = argc > 1 ? juce::File(argv[1]) :
      juce::File::getSpecialLocation(juce::File::tempDirectory)
          .getChildFile("fm-ui-polish-renders");
  check(output.createDirectory().wasOk(), "Snapshot output directory is writable");
  {
    FunkyMooseAudioProcessor source, restored;
    check(source.apvts.getParameter("skin")->getAllValueStrings().size() == 12,
          "Original automatable skin choices keep their indices and count");
    std::vector<float> before;
    for (auto *parameter : source.getParameters()) before.push_back(parameter->getValue());
    source.setGenreSkin(4);
    size_t index = 0;
    for (auto *parameter : source.getParameters())
      check(parameter->getValue() == before[index++], "Genre theme does not change sound parameters");
    juce::MemoryBlock state;
    source.getStateInformation(state);
    restored.setStateInformation(state.getData(), (int)state.getSize());
    check(restored.getGenreSkin() == 4, "Genre theme survives session state roundtrip");
    auto legacy = source.apvts.copyState();
    legacy.removeProperty("editorGenreSkin", nullptr);
    auto xml = legacy.createXml();
    juce::AudioProcessor::copyXmlToBinary(*xml, state);
    restored.setStateInformation(state.getData(), (int)state.getSize());
    check(restored.getGenreSkin() == -1, "Old sessions retain their original skin behaviour");
  }
  // Exercise all palettes from real session parameters, including inactive FX.
  for (int skin = 0; skin < 12 + Skins::genreCount; ++skin) {
    FunkyMooseAudioProcessor processor;
    processor.setRateAndBufferSizeDetails(48000.0, 128);
    processor.prepareToPlay(48000.0, 128);
    processor.apvts.getParameter("skin")->setValueNotifyingHost(skin < 12 ? skin / 11.0f : 0.0f);
    processor.setGenreSkin(skin < 12 ? -1 : skin - 12);
    auto editor = std::make_unique<FunkyMooseAudioProcessorEditor>(processor);
    editor->setVisible(true); // A DAW makes its hosted editor visible too.
    std::vector<juce::Slider *> sliders;
    std::vector<juce::Button *> buttons;
    collect(*editor, sliders, buttons);
    check(sliders.size() == 32, "All 32 parameter knobs remain available");
    for (auto *slider : sliders) {
      const auto value = slider->getValue();
      const auto label = slider->getTextFromValue(value);
      check(label.contains("dB") || label.contains("ms") || label.contains("Hz")
            || label.contains("%"), "Knob value includes a meaningful unit");
      const auto parsed = slider->getValueFromText(label);
      const auto tolerance = slider->getMaximum() > 1.0 ? 0.51 : 0.0051;
      check(std::abs(parsed - value) <= tolerance,
            "Formatted value round-trips without changing parameter scale");
    }
    for (int width : {1024, 1440}) {
      editor->setSize(width, width * 9 / 16);
      // Service the real JUCE async/timer callbacks before checking rendered state.
      CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.08, false);
      juce::Timer::callPendingTimersSynchronously();
      // Check real hit targets under the editor's scaling transform. A callback
      // alone would miss controls hidden beneath another component.
      for (int choice : {1, 2, 0, 3}) {
        juce::Button* target = nullptr;
        for (auto* button : buttons)
          if (button->getComponentID() == "cab-choice-" + juce::String(choice))
            target = button;
        check(target != nullptr, "Every cabinet type has a direct selector");
        if (target == nullptr) continue;
        const auto centre = editor->getLocalPoint(target, target->getLocalBounds().getCentre());
        if (editor->getComponentAt(centre) != target && skin == 0)
          std::cout << "HIT target=" << target->getComponentID() << " point=" << centre.toString()
                    << " actual=" << (editor->getComponentAt(centre) == nullptr ? "null"
                        : editor->getComponentAt(centre)->getName()) << '\n';
        check(editor->getComponentAt(centre) == target,
              "Cabinet selector is reachable at its visible centre");
        target->triggerClick();
        serviceUntil([&] {
          return (int)processor.apvts.getRawParameterValue("cabType")->load() == choice
              && target->getToggleState();
        });
        check((int)processor.apvts.getRawParameterValue("cabType")->load() == choice,
              "Cabinet click updates the host parameter without a popup or file chooser");
        check(target->getToggleState(), "Cabinet selection is visibly highlighted");
      }
      auto* cabParameter = processor.apvts.getParameter("cabType");
      cabParameter->setValueNotifyingHost(cabParameter->convertTo0to1(2.0f));
      serviceUntil([&] {
        for (auto* button : buttons)
          if (button->getComponentID().startsWith("cab-choice-")
              && button->getToggleState() != (button->getComponentID() == "cab-choice-2"))
            return false;
        return true;
      });
      for (auto* button : buttons)
        if (button->getComponentID().startsWith("cab-choice-"))
          check(button->getToggleState() == (button->getComponentID() == "cab-choice-2"),
                "Host cabinet automation updates all visible selectors");
      for (auto* button : buttons)
        if (button->getComponentID() == "di-phase-align") {
          const auto centre = editor->getLocalPoint(button, button->getLocalBounds().getCentre());
          check(editor->getComponentAt(centre) == button, "DI phase switch is reachable at its visible centre");
          const auto initial = button->getToggleState();
          button->setToggleState(!initial, juce::sendNotificationSync);
          check((processor.apvts.getRawParameterValue("diPhaseAlign")->load() > 0.5f) == !initial,
                "Visible DI phase switch retains its host parameter binding");
          button->setToggleState(initial, juce::sendNotificationSync);
        }
      // Header controls are arranged in two non-overlapping rows.
      for (size_t i = 0; i < buttons.size(); ++i) {
        auto *a = buttons[i];
        if (!a->isVisible() || a->getY() >= 100) continue;
        for (size_t j = i + 1; j < buttons.size(); ++j) {
          auto *b = buttons[j];
          if (b->isVisible() && b->getY() < 100 && a->getParentComponent() == b->getParentComponent())
            check(!a->getBounds().intersects(b->getBounds()),
                  "Header controls do not overlap at supported sizes");
        }
      }
      for (auto *slider : sliders)
        check(slider->getAlpha() >= 0.75f,
              "Inactive module knobs retain readable contrast");
      for (auto *slider : sliders)
        if (slider->getComponentID() == "OCT")
          check(slider->getAlpha() < 1.0f,
                "Inactive Octaver presentation has actually updated");
      capture(*editor, output.getChildFile("skin-" + juce::String(skin)
            + "-" + juce::String(width) + ".png"));
      auto& hardware = dynamic_cast<FunkyMooseLookAndFeel&>(editor->getLookAndFeel());
      const auto warmedCaps = hardware.getKnobCacheBuildCount();
      check(warmedCaps > 0 && warmedCaps <= 32, "Static knob caps use a bounded shared size cache");
      const auto oldValue = sliders.front()->getValue();
      sliders.front()->setValue(sliders.front()->getMaximum());
      const auto repaint = editor->createComponentSnapshot(editor->getLocalBounds());
      check(repaint.isValid() && hardware.getKnobCacheBuildCount() == warmedCaps,
            "Parameter repaint reuses caps and shadows instead of rebuilding them");
      sliders.front()->setValue(oldValue);
    }
    if (skin == 0) {
      processor.setGenreSkin(5);
      CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.08, false);
      juce::Timer::callPendingTimersSynchronously();
      bool updated = false;
      for (auto *button : buttons)
        updated |= button->getButtonText() == "Electro / Synth";
      check(updated, "Open editor applies a genre change through its message-thread refresh");
      capture(*editor, output.getChildFile("genre-switch-live.png"));
    }
    for (auto *button : buttons)
      if (button->getTitle() == "Octaver") {
        const auto initial = button->getToggleState();
        button->setToggleState(!initial, juce::sendNotificationSync);
        check((processor.apvts.getRawParameterValue("octOn")->load() > 0.5f)
                  == !initial, "Visible power switch retains its host parameter binding");
        button->setToggleState(initial, juce::sendNotificationSync);
      }
  }
  std::cout << "Editor failures=" << failures << '\n';
  return failures == 0 ? 0 : 1;
}
