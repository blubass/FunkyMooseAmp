#include "PluginEditor.h"
#include "BinaryData.h"
#include "ui/HardwareSurface.h"

static void initKnob(juce::Slider &s) {
  s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
  s.setRange(0.0, 1.0, 0.0);
  s.setSkewFactor(1.0);
}

FunkyMooseAudioProcessorEditor::FunkyMooseAudioProcessorEditor(
    FunkyMooseAudioProcessor &p)
    : juce::AudioProcessorEditor(&p), processor(p), inVu(*this), outVu(*this),
      compGr(*this) {
  // 1. Initialize Palette and LookAndFeel FIRST
  const int skinIndex = (int)p.apvts.getRawParameterValue("skin")->load();
  currentPalette = processor.getGenreSkin() >= 0
                       ? Skins::getGenrePalette(processor.getGenreSkin())
                       : Skins::getPalette(skinIndex);
  setLookAndFeel(&lookAndFeel);
  lookAndFeel.setColors(currentPalette.accent, currentPalette.secondaryAccent,
                        currentPalette.knob, currentPalette.knobIndicator);

  inVu.meterLabel = "INPUT";
  outVu.meterLabel = "OUTPUT";
  compGr.meterLabel = "GR";

  compGr.setGRMode(true);
  compGr.setVertical(true);
  content.addAndMakeVisible(compGr);

  // Helper: load an image by trying multiple BinaryData resource names.
  // (The generated symbol name depends on the original filename.)
  const auto loadImageByName = [](std::initializer_list<const char *> names) {
    for (auto *n : names) {
      int dataSize = 0;
      if (auto *data = BinaryData::getNamedResource(n, dataSize))
        return juce::ImageCache::getFromMemory(data, dataSize);
    }

    // Fallback: scan BinaryData for anything that looks like an elch image
    for (int i = 0; BinaryData::namedResourceList[i] != nullptr; ++i) {
      const juce::String nm(BinaryData::namedResourceList[i]);

      if (nm.containsIgnoreCase("elch") && nm.containsIgnoreCase("png")) {
        int dataSize = 0;
        if (auto *data = BinaryData::getNamedResource(
                BinaryData::namedResourceList[i], dataSize))
          return juce::ImageCache::getFromMemory(data, dataSize);
      }
    }

    return juce::Image{};
  };

  // Load UI assets from BinaryData (keeps it crisp + self-contained)
  lookAndFeel.setKnobBig(juce::ImageCache::getFromMemory(
      BinaryData::knob_big_png, BinaryData::knob_big_pngSize));
  lookAndFeel.setKnobSmall(juce::ImageCache::getFromMemory(
      BinaryData::knob_small_png, BinaryData::knob_small_pngSize));
  lookAndFeel.setKnobSpec(juce::ImageCache::getFromMemory(
      BinaryData::knob_spec_png, BinaryData::knob_spec_pngSize));
  lookAndFeel.setKnobScratches(juce::ImageCache::getFromMemory(
      BinaryData::knob_scratches_png, BinaryData::knob_scratches_pngSize));
  lookAndFeel.setMetalOverlay(juce::ImageCache::getFromMemory(
      BinaryData::metal_tile_png, BinaryData::metal_tile_pngSize));

  addAndMakeVisible(content);
  content.setOpaque(true);
  setOpaque(true);

  // We are using a manually managed Framebuffer Cache (cachedContentBackground)
  // for the static background to achieve maximum performance.
  // Dynamic elements (Meters, Glows) are drawn on top.

  for (auto *k : {&gainKnob,     &bassKnob,     &midKnob,        &trebleKnob,
                  &volumeKnob,   &compInKnob,   &compThreshKnob, &compMakeKnob,
                  &compAtkKnob,  &compRelKnob,  &compMixKnob,    &oct1Knob,
                  &oct2Knob,     &octMixKnob,   &envAtkKnob,     &envDecKnob,
                  &envRangeKnob, &phRateKnob,   &phColKnob,      &phMixKnob,
                  &chRateKnob,   &chDepthKnob,  &chMixKnob,
                  &chCrossoverKnob, &outKnob,   &mixKnob,        &monoMakerKnob,
                  &mojoLoKnob,   &mojoHiKnob,   &sagKnob,        &thicknessKnob, &irMixKnob}) {
    content.addAndMakeVisible(*k);

    // Init Logic (Inline) + POPUP ENABLED
    k->setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    k->setRange(0.0, 1.0, 0.0);
    k->setSkewFactor(1.0);

    // Enable popup bubble on Drag (true) and Hover (true)
    // Parent is *this* (the editor), so it floats over everything
    k->setPopupDisplayEnabled(true, true, this);
    k->setNumDecimalPlacesToDisplay(2);
  }

  // Set Knob Groups for Color Coding (Eden Style)
  auto setGroup = [&](std::initializer_list<juce::Slider *> sliders,
                      juce::String id) {
    for (auto *s : sliders)
      s->setComponentID(id);
  };

  setGroup({&gainKnob, &bassKnob, &midKnob, &trebleKnob, &volumeKnob, &sagKnob}, "AMP");
  setGroup({&outKnob, &mixKnob, &monoMakerKnob, &thicknessKnob}, "MASTER");
  setGroup({&mojoLoKnob, &mojoHiKnob}, "FX"); // Using FX color for Mojo tuning
  setGroup({&compInKnob, &compThreshKnob, &compMakeKnob, &compAtkKnob,
            &compRelKnob, &compMixKnob},
           "COMP");
  setGroup({&oct1Knob, &oct2Knob, &octMixKnob}, "OCT");
  setGroup({&envAtkKnob, &envDecKnob, &envRangeKnob}, "ENV");
  setGroup({&phRateKnob, &phColKnob, &phMixKnob}, "PH");
  setGroup({&chRateKnob, &chDepthKnob, &chMixKnob, &chCrossoverKnob}, "CH");

  // Specific Branding for VIP knobs
  gainKnob.setName("GAIN_AMP");
  outKnob.setName("MASTER_OUT");

  for (auto* rocker : {&lowCutToggle, &tubeToggle, &slapToggle, &autoGateToggle, &monoMakerToggle})
    rocker->getProperties().set("hardwareRocker", true);

  // Cabinet selection must not depend on a transient host popup. Loading a new
  // file is separate from selecting an already loaded custom IR.
  const char* cabNames[] = {"OFF", "4x10", "1x15", "CUSTOM IR"};
  for (size_t i = 0; i < cabChoices.size(); ++i) {
    auto& button = cabChoices[i];
    button.setButtonText(cabNames[i]);
    button.setComponentID("cab-choice-" + juce::String((int)i));
    button.setName("Cabinet " + juce::String(cabNames[i]));
    button.getProperties().set("cabinetChoice", true);
    button.getProperties().set("secondaryControl", true);
    button.onClick = [this, i] {
      if (auto* parameter = processor.apvts.getParameter("cabType")) {
        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost(parameter->convertTo0to1((float)i));
        parameter->endChangeGesture();
      }
    };
    content.addAndMakeVisible(button);
  }
  loadIRButton.setComponentID("cab-load-ir");
  loadIRButton.getProperties().set("warmControl", true);
  savePresetButton.getProperties().set("warmControl", true);
  loadIRButton.setTooltip("Load a custom cabinet impulse response (WAV / AIFF)");
  loadIRButton.onClick = [this] { openIrChooser(); };
  content.addAndMakeVisible(loadIRButton);

  masterOn.setButtonText("");
  masterOn.setName("mainToggle");
  content.addAndMakeVisible(masterOn);

  tubeToggle.setButtonText("");
  content.addAndMakeVisible(tubeToggle);

  ampOnToggle.setButtonText("");
  ampOnToggle.setName("mainToggle");
  content.addAndMakeVisible(ampOnToggle);

  lowCutToggle.setButtonText("");
  content.addAndMakeVisible(lowCutToggle);

  ampAutoGainToggle.setButtonText("");
  ampAutoGainToggle.setName("ampAutoGain");
  content.addAndMakeVisible(ampAutoGainToggle);

  compAutoMakeupToggle.setButtonText("");
  compAutoMakeupToggle.setName("compAutoMakeup");
  content.addAndMakeVisible(compAutoMakeupToggle);

  ratioBox.addItem("4:1", 1);
  ratioBox.addItem("8:1", 2);
  ratioBox.addItem("12:1", 3);
  ratioBox.addItem("20:1", 4);
  ratioBox.setSelectedId(1);
  content.addAndMakeVisible(ratioBox);

  // Module toggles (tiny lamps)
  // The `masterOn` toggle is now handled separately above.
  for (auto *t : {&compOn, &octOn, &envOn, &phaserOn, &chorusOn,
                  &fxParallelToggle, &slapToggle}) {
    t->setButtonText("");
    t->setToggleState(t == &fxParallelToggle ? false : true,
                      juce::dontSendNotification);
    content.addAndMakeVisible(*t);
  }

  using Power = std::pair<juce::ToggleButton *, const char *>;
  for (const auto &power : {Power{&ampOnToggle, "Amp"}, {&compOn, "Compressor"},
                           {&octOn, "Octaver"}, {&envOn, "Envelope"},
                           {&phaserOn, "Phaser"}, {&chorusOn, "Chorus"},
                           {&masterOn, "Master"}}) {
    power.first->setName(juce::String(power.second) + " ON / OFF");
    power.first->setTitle(power.second);
    power.first->setTooltip(juce::String(power.second) + " ON / OFF");
  }
  ampAutoGainToggle.setButtonText("AUTO");
  compAutoMakeupToggle.setButtonText("AUTO");
  fxParallelToggle.setButtonText("PAR");

  // Punch button (separate on purpose: it's a real button, not a tiny lamp)
  punchButton.setClickingTogglesState(true);
  punchButton.setName("punchButton");
  content.addAndMakeVisible(punchButton);

  // NEW: Tooltip Toggle
  content.addAndMakeVisible(toggleTooltips);
  toggleTooltips.setButtonText("Values");
  toggleTooltips.setName("tooltipToggle");
  toggleTooltips.setToggleState(true, juce::dontSendNotification);
  toggleTooltips.onClick = [this] {
    const bool show = toggleTooltips.getToggleState();
    for (auto *k :
         {&gainKnob,      &bassKnob,    &midKnob,        &trebleKnob,
          &volumeKnob,    &compInKnob,  &compThreshKnob, &compMakeKnob,
          &compAtkKnob,   &compRelKnob, &compMixKnob,    &oct1Knob,
          &oct2Knob,      &octMixKnob,  &envAtkKnob,     &envDecKnob,
          &envRangeKnob,  &phRateKnob,  &phColKnob,      &phMixKnob,
          &chRateKnob,    &chDepthKnob, &chMixKnob,      &chCrossoverKnob,
          &outKnob,       &mixKnob, &monoMakerKnob, &irMixKnob,    &mojoLoKnob,
          &mojoHiKnob,    &sagKnob,     &thicknessKnob}) {
      k->setPopupDisplayEnabled(show, show, this);
    }
  };

  content.addAndMakeVisible(midiLearnBtn);
  midiLearnBtn.setButtonText("MIDI LRN");
  midiLearnBtn.setName("tooltipToggle"); // Use same styling as tooltip button
  midiLearnBtn.onClick = [this] {
    if (!processor.isMidiLearnActive.load()) {
      processor.isMidiLearnActive.store(true);
      midiLearnBtn.setButtonText("TURN KNOB...");
      // For TextButton text color is usually determined by LookAndFeel, but we
      // can set the background.
    } else {
      processor.isMidiLearnActive.store(false);
      midiLearnBtn.setButtonText("MIDI LRN");
    }
  };

  content.addAndMakeVisible(irMixKnob);

  autoGainToggle.setButtonText("");
  autoGainToggle.setName("autoGain");
  content.addAndMakeVisible(autoGainToggle);

  autoGateToggle.setButtonText("");
  content.addAndMakeVisible(autoGateToggle);

  compOn.setButtonText("");
  compOn.setName("mainToggle");
  content.addAndMakeVisible(compOn);

  monoMakerToggle.setButtonText("");
  content.addAndMakeVisible(monoMakerToggle);
  diPhaseToggle.setComponentID("di-phase-align");
  diPhaseToggle.setTitle("DI Phase Alignment");
  diPhaseToggle.getProperties().set("secondaryControl", true);
  diPhaseToggle.setTooltip("Refined sound: align the blended DI bass phase to amp / low cut / built-in cabinets. 0% Amp stays raw. Custom IR and modulation phase are not universally corrected.");
  content.addAndMakeVisible(diPhaseToggle);

  tunerToggle.setButtonText("TUNER");
  tunerToggle.setName("tunerToggle");
  tunerToggle.setClickingTogglesState(true);
  tunerToggle.setColour(juce::ToggleButton::textColourId, juce::Colours::white);
  content.addAndMakeVisible(tunerToggle);

  tunerOverlay = std::make_unique<TunerComponent>(processor.getTunerAnalyzer());

  // --- SKIN SELECTOR (Genau wie Preset Menü) ---
  int currentSkin = (int)processor.apvts.getRawParameterValue("skin")->load();
  auto skinNames = processor.apvts.getParameter("skin")->getAllValueStrings();
  skinButton.setButtonText("Skin: " + skinNames[currentSkin]); 
  content.addAndMakeVisible(skinButton);
  content.addAndMakeVisible(processingModeButton);
  content.addAndMakeVisible(soundButton);soundButton.setName("tooltipToggle");
  soundButton.setTooltip("Refined sound: antialiased output and working level match. Original preserves earlier sessions. Saved with the session.");
  soundButton.onClick=[this]{processor.setRefinedSound(!processor.isRefinedSound());};
  processingModeButton.setName("tooltipToggle");
  processingModeButton.setTooltip("Live: fast monophonic octaver. Studio: original FFT octaver. Switch between performances; applying the mode briefly restarts the delay paths. Wait for stopped transport. Saved with the session, not sound presets.");
  processingModeButton.onClick = [this] {
    processor.requestLiveMode(!processor.getRequestedLiveMode());
  };
  if (processor.getProcessingLatencyMs() > 0.0f)
    processingModeButton.setButtonText(juce::String(processor.isLiveMode() ? "LIVE " : "STUDIO ")
        + juce::String(processor.getProcessingLatencyMs(), 2) + " ms");
  skinButton.setName("tooltipToggle"); // Same sleek black style
  skinButton.onClick = [this, skinNames] {
    juce::PopupMenu menu;
    menu.addSectionHeader("Music styles - visual only");
    const int genre = processor.getGenreSkin();
    for (int i = 0; i < Skins::genreCount; ++i)
      menu.addItem(100 + i, Skins::genreName(i), true, genre == i);
    juce::PopupMenu originals;
    const int base = (int)processor.apvts.getRawParameterValue("skin")->load();
    for (int i = 0; i < skinNames.size(); ++i)
      originals.addItem(i + 1, skinNames[i], true, genre < 0 && base == i);
    menu.addSubMenu("Original skins", originals);
    juce::Component::SafePointer<FunkyMooseAudioProcessorEditor> safe(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&skinButton),
      [safe](int result) {
        if (safe == nullptr || result == 0) return;
        if (result >= 100 && result < 100 + Skins::genreCount) {
          safe->processor.setGenreSkin(result - 100);
        } else if (result >= 1 && result <= 12) {
          safe->processor.setGenreSkin(-1);
          auto *parameter = safe->processor.apvts.getParameter("skin");
          parameter->beginChangeGesture();
          parameter->setValueNotifyingHost(parameter->getNormalisableRange()
                                            .convertTo0to1((float)(result - 1)));
          parameter->endChangeGesture();
        }
        safe->refreshSkin();
      });
  };

  tunerOverlay->prepare(processor.getSampleRate());
  content.addChildComponent(*tunerOverlay);

  tunerToggle.onClick = [this] {
    const bool on = tunerToggle.getToggleState();
    tunerOverlay->setVisible(on);
    inVu.setVisible(!on);
  };

  content.addAndMakeVisible(statsHUD);
  statsHUD.setInterceptsMouseClicks(false, false);

  content.addAndMakeVisible(midiIndicator);
  midiIndicator.setInterceptsMouseClicks(false, false);

  // NEW: Mono Input Toggle (Standalone focus)
  monoInputButton.setButtonText("MONO");
  monoInputButton.setName("monoInput"); // ID for LookAndFeel logic
  monoInputButton.setClickingTogglesState(true);

  if (processor.wrapperType != juce::AudioProcessor::wrapperType_Standalone) {
    monoInputButton.setEnabled(false);
    monoInputButton.setAlpha(0.76f);
    monoInputButton.setTooltip(
        "MONO (Standalone Only): Mirrors Input 1 to L/R to avoid noise.");
  } else {
    monoInputButton.setTooltip("MONO: Mirrors Input 1 to L/R in Standalone to "
                               "avoid noise from open inputs.");
  }
  monoInputButton.setColour(juce::ToggleButton::tickColourId,
                            juce::Colours::transparentBlack);
  monoInputButton.setColour(juce::ToggleButton::textColourId,
                            juce::Colours::white);
  content.addAndMakeVisible(monoInputButton);

  if (processor.wrapperType != juce::AudioProcessor::wrapperType_Standalone) {
    monoInputButton.setEnabled(false);
    monoInputButton.setAlpha(0.76f);
  }

  // PRESETS Header (Must be Added to Content!)
  content.addAndMakeVisible(presetSelector);
  presetSelector.setButtonText("Default");

  content.addAndMakeVisible(savePresetButton);
  content.addAndMakeVisible(openFolderButton);

  content.addAndMakeVisible(inVu);
  octOn.setName("mainToggle");
  envOn.setName("mainToggle");
  phaserOn.setName("mainToggle");
  chorusOn.setName("mainToggle");

  content.addAndMakeVisible(outVu);
  content.addAndMakeVisible(elch);
  elch.setInterceptsMouseClicks(false, false);
  elch.setAlwaysOnTop(true);
  elch.toFront(false);

  content.addAndMakeVisible(overlayComp);
  overlayComp.setInterceptsMouseClicks(false, false);
  overlayComp.setImagePlacement(juce::RectanglePlacement::stretchToFit);

  // Preset UI
  presetSelector.onClick = [this] {
    // Build menu
    juce::PopupMenu m;

    // Factory Section
    m.addSectionHeader("Factory Bank");
    for (const auto &p : processor.getPresetList()) {
      if (p.startsWith("F:")) {
        juce::String name = p.substring(2);
        m.addItem(name, [this, name] {
          processor.loadPreset(name);
          presetSelector.setButtonText(name);
        });
      }
    }

    // User Section
    m.addSeparator();
    m.addSectionHeader("User Bank");

    bool hasUser = false;
    for (const auto &p : processor.getPresetList()) {
      if (p.startsWith("U:")) {
        hasUser = true;
        juce::String name = p.substring(2);
        m.addItem(name, [this, name] {
          processor.loadPreset(name);
          presetSelector.setButtonText(name);
        });
      }
    }

    if (!hasUser)
      m.addItem("(No User Presets)", false, false, nullptr);

    m.showMenuAsync(juce::PopupMenu::Options()
                        .withTargetComponent(presetSelector)
                        .withStandardItemHeight(
                            54)); // More compact than 110, but still large
  };

  savePresetButton.onClick = [this] {
    juce::String current = processor.currentPresetName;
    bool isUser = false;
    if (current.isNotEmpty()) {
      auto file = processor.getPresetsFolder().getChildFile(current + ".xml");
      if (file.existsAsFile())
        isUser = true;
    }

    auto showSaveAs = [this](juce::String suggestedName) {
      auto *aw = new juce::AlertWindow(
          "Save Preset", "Enter a name for your preset:", juce::AlertWindow::NoIcon);
      aw->addTextEditor("name", suggestedName, "");
      aw->addButton("OK", 1, juce::KeyPress(juce::KeyPress::returnKey));
      aw->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));

      aw->enterModalState(
          true, juce::ModalCallbackFunction::create([this, aw](int result) {
            if (result == 1) {
              juce::String name = aw->getTextEditorContents("name");
              if (name.isNotEmpty()) {
                processor.savePreset(name);
                presetSelector.setButtonText(name);
              }
            }
            delete aw;
          }));
    };

    if (isUser) {
      juce::PopupMenu m;
      m.addItem(1, "Overwrite '" + current + "'");
      m.addItem(2, "Save As...");

      m.showMenuAsync(
          juce::PopupMenu::Options().withTargetComponent(savePresetButton),
          [this, current, showSaveAs](int result) {
            if (result == 1) {
              processor.savePreset(current);
            } else if (result == 2) {
              showSaveAs(current);
            }
          });
    } else {
      showSaveAs(current.isNotEmpty() ? current : "New Preset");
    }
  };

  openFolderButton.onClick = [this] {
    processor.getPresetsFolder().revealToUser();
  };

  // Enforce 16:9 Aspect Ratio (2048 x 1152)
  double ratio = (double)designW / (double)designH;
  setResizable(true, true);
  getConstrainer()->setFixedAspectRatio(ratio);

  // Min: 1024x576 (50%), Max: 3072x1728 (150%)
  setResizeLimits(1024, (int)(1024.0 / ratio), 3072, (int)(3072.0 / ratio));

  auto editorBounds = processor.getLastEditorBounds();
  setSize(editorBounds.getWidth(), editorBounds.getHeight());

  // CONNECTIONS
  using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
  using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
  using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

  auto &ts = processor.apvts;

  // Set L&F colors immediately
  elch.setColors(currentPalette.elchEye, currentPalette.elchGlow);
  elch.setBackgroundColor(currentPalette.accent.darker().withAlpha(0.2f));

  // Load Assets
  auto elchImg = juce::ImageCache::getFromMemory(
      BinaryData::elch_vintage_png, BinaryData::elch_vintage_pngSize);
  elch.setElchImage(elchImg);

  // Modern v3 chassis draws its own beveled anodized frame — hide legacy tolex overlay
  overlayComp.setImage(juce::Image());
  overlayComp.setVisible(false);

  // Amp
  slapAtt = std::make_unique<BA>(ts, "slap", slapToggle);
  tubeAtt = std::make_unique<BA>(ts, "tubeOn", tubeToggle);
  lowCutAtt = std::make_unique<BA>(ts, "lowCutOn", lowCutToggle);
  ampOnAtt = std::make_unique<BA>(ts, "ampOn", ampOnToggle);
  gainAtt = std::make_unique<SA>(ts, "ampGain", gainKnob);
  bassAtt = std::make_unique<SA>(ts, "ampBass", bassKnob);
  midAtt = std::make_unique<SA>(ts, "ampMid", midKnob);
  trebleAtt = std::make_unique<SA>(ts, "ampTreble", trebleKnob);
  volAtt = std::make_unique<SA>(ts, "ampVolume", volumeKnob);
  ampAutoGainAtt = std::make_unique<BA>(ts, "ampAutoGain", ampAutoGainToggle);
  ampSagAtt = std::make_unique<SA>(ts, "ampSag", sagKnob);

  // Comp
  compOnAtt = std::make_unique<BA>(ts, "compOn", compOn);
  punchAtt = std::make_unique<BA>(ts, "punch", punchButton);
  compInAtt = std::make_unique<SA>(ts, "compInput", compInKnob);
  compThrAtt = std::make_unique<SA>(ts, "compThresh", compThreshKnob);
  compMkAtt = std::make_unique<SA>(ts, "compMakeup", compMakeKnob);
  compAtkAtt = std::make_unique<SA>(ts, "compAttack", compAtkKnob);
  compRelAtt = std::make_unique<SA>(ts, "compRelease", compRelKnob);
  compMixAtt = std::make_unique<SA>(ts, "compMix", compMixKnob);
  mojoLoAttach =
      std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
          processor.apvts, "mojoCrossover", mojoLoKnob);
  mojoHiAttach =
      std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
          processor.apvts, "mojoClank", mojoHiKnob);
  compAutoMakeupAtt =
      std::make_unique<BA>(ts, "compAutoMakeup", compAutoMakeupToggle);
  tunerAttachment = std::make_unique<BA>(ts, "tunerOn", tunerToggle);
  compRatAtt = std::make_unique<CA>(ts, "compRatio", ratioBox);
  // Sicherheits-Fallback: Items explizit neu setzen, falls Attachment sie
  // geleert hat
  if (ratioBox.getNumItems() == 0) {
    ratioBox.addItem("4:1", 1);
    ratioBox.addItem("8:1", 2);
    ratioBox.addItem("12:1", 3);
    ratioBox.addItem("20:1", 4);
  }

  // FX
  octOnAtt = std::make_unique<BA>(ts, "octOn", octOn);
  // octModern attachment removed
  oct1Att = std::make_unique<SA>(ts, "oct1", oct1Knob);
  oct2Att = std::make_unique<SA>(ts, "oct2", oct2Knob);
  octMixAtt = std::make_unique<SA>(ts, "octMix", octMixKnob);

  envOnAtt = std::make_unique<BA>(ts, "envOn", envOn);
  envAtkAtt = std::make_unique<SA>(ts, "envAttack", envAtkKnob);
  envDecAtt = std::make_unique<SA>(ts, "envDecay", envDecKnob);
  envRngAtt = std::make_unique<SA>(ts, "envRange", envRangeKnob);

  masterOnAtt = std::make_unique<BA>(ts, "masterOn", masterOn);
  autoGateAtt = std::make_unique<BA>(ts, "autoGate", autoGateToggle);

  phOnAtt = std::make_unique<BA>(ts, "phaserOn", phaserOn);
  phRateAtt = std::make_unique<SA>(ts, "phRate", phRateKnob);
  phColAtt = std::make_unique<SA>(ts, "phColour", phColKnob);
  phMixAtt = std::make_unique<SA>(ts, "phMix", phMixKnob);

  chOnAtt = std::make_unique<BA>(ts, "chorusOn", chorusOn);
  chRateAtt = std::make_unique<SA>(ts, "chRate", chRateKnob);
  chDepthAtt = std::make_unique<SA>(ts, "chDepth", chDepthKnob);
  chMixAtt = std::make_unique<SA>(ts, "chMix", chMixKnob);
  chCrossoverAtt = std::make_unique<SA>(ts, "chCrossover", chCrossoverKnob);

  outAtt = std::make_unique<SA>(ts, "masterOut", outKnob);
  mixAtt = std::make_unique<SA>(ts, "masterMix", mixKnob);
  monoMakerAtt = std::make_unique<SA>(ts, "monoMaker", monoMakerKnob);
  monoMakerOnAtt = std::make_unique<BA>(ts, "monoMakerOn", monoMakerToggle);
  diPhaseAtt = std::make_unique<BA>(ts, "diPhaseAlign", diPhaseToggle);
  thicknessAtt = std::make_unique<SA>(ts, "outThickness", thicknessKnob);
  autoGainAtt = std::make_unique<BA>(ts, "autoGain", autoGainToggle);
  fxParallelAtt = std::make_unique<BA>(ts, "fxParallel", fxParallelToggle);
  irMixAtt = std::make_unique<SA>(ts, "irMix", irMixKnob);
  monoInputAtt = std::make_unique<BA>(ts, "forceMonoInput", monoInputButton);

  // Only presentation changes: parameter ranges and host automation stay intact.
  auto display = [](juce::Slider &knob, const juce::String &title,
                    const juce::String &unit, double scale = 1.0) {
    knob.setTitle(title);
    knob.textFromValueFunction = [unit, scale](double value) {
      return juce::String(value * scale, unit == "Hz" || unit == "%" ? 0 : 1)
             + " " + unit;
    };
    knob.valueFromTextFunction = [scale](const juce::String &text) {
      return text.getDoubleValue() / scale;
    };
  };
  // Keep the popup outside the scaled canvas; it remains a 17px value badge.
  auto badge = [&](juce::Slider &knob, const char *title, const char *unit,
                   double scale = 1.0) {
    display(knob, title, unit, scale);
    knob.setPopupDisplayEnabled(true, true, this);
  };
  badge(gainKnob, "Amp Gain", "dB");
  badge(bassKnob, "Bass", "dB");
  badge(midKnob, "Mid", "dB");
  badge(trebleKnob, "Treble", "dB");
  badge(volumeKnob, "Amp Volume", "dB");
  badge(compInKnob, "Comp Input", "dB");
  badge(compThreshKnob, "Threshold", "dB");
  badge(compMakeKnob, "Makeup", "dB");
  badge(outKnob, "Master Output", "dB");
  badge(compAtkKnob, "Comp Attack", "ms");
  badge(compRelKnob, "Comp Release", "ms");
  badge(chCrossoverKnob, "Chorus Crossover", "Hz");
  badge(monoMakerKnob, "Mono Frequency", "Hz");
  badge(mojoLoKnob, "Mojo Low", "Hz");
  badge(mojoHiKnob, "Mojo High", "Hz");
  for (auto *knob : {&compMixKnob, &oct1Knob, &oct2Knob, &octMixKnob,
                     &envRangeKnob, &phMixKnob, &chMixKnob, &mixKnob,
                     &irMixKnob, &sagKnob, &thicknessKnob})
    badge(*knob, "Amount", "%");
  // These controls are normalized amounts, not literal seconds or hertz.
  for (auto *knob : {&envAtkKnob, &envDecKnob, &phRateKnob, &phColKnob,
                     &chRateKnob, &chDepthKnob})
    badge(*knob, "Modulation", "%", 100.0);

  updateStaticBackground();
  updateGlowCaches();

  startTimerHz(30);
  refreshSkin();
}

FunkyMooseAudioProcessorEditor::~FunkyMooseAudioProcessorEditor() {
  stopTimer();
  setLookAndFeel(nullptr);
}
void FunkyMooseAudioProcessorEditor::refreshSkin() {
  const int base = juce::jlimit(0, 11,
      (int)processor.apvts.getRawParameterValue("skin")->load());
  const int genre = processor.getGenreSkin();
  if (base == displayedBaseSkin && genre == displayedGenreSkin) return;
  displayedBaseSkin = base;
  displayedGenreSkin = genre;
  ensureCachedTextures(genre >= 0 ? 0 : base);
  currentPalette = genre >= 0 ? Skins::getGenrePalette(genre) : Skins::getPalette(base);
  lookAndFeel.setColors(currentPalette.accent, currentPalette.secondaryAccent,
                       currentPalette.knob, currentPalette.knobIndicator);
  elch.setColors(currentPalette.elchEye, currentPalette.elchGlow);
  elch.setBackgroundColor(currentPalette.accent.darker().withAlpha(0.2f));
  auto names = processor.apvts.getParameter("skin")->getAllValueStrings();
  skinButton.setButtonText(genre >= 0 ? Skins::genreName(genre) : "Skin: " + names[base]);
  skinButton.setTooltip("Visual theme only; does not change your sound");
  updateStaticBackground();
  updateGlowCaches();
  content.repaint();
}

struct FunkyMooseAudioProcessorEditor::LayoutRects {
  juce::Rectangle<float> plate;
  juce::Rectangle<float> topBar;
  juce::Rectangle<float> chainBar;

  juce::Rectangle<float> meter;
  juce::Rectangle<float> amp;
  juce::Rectangle<float> cab;
  juce::Rectangle<float> comp;
  juce::Rectangle<float> fx;
  juce::Rectangle<float> master;
  juce::Rectangle<float> outVuArea;
  juce::Rectangle<float> elchArea;

  std::array<juce::Rectangle<float>, 4> fxSlots;
  std::array<juce::String, 4> fxNames{"OCTAVER", "ENVELOPE", "PHASER",
                                      "CHORUS"};
};

void FunkyMooseAudioProcessorEditor::ensureCachedTextures(int skinIndex) {
  // Plate cache: contains pitting and scratch overlays drawn into a
  // transparent image the size of the design canvas.
  if (cachedPlateTexture.isNull() || cachedPlateTexture.getWidth() != designW ||
      cachedPlateTexture.getHeight() != designH) {
    cachedPlateTexture = juce::Image(juce::Image::ARGB, designW, designH, true);
    juce::Graphics ig(cachedPlateTexture);
    ig.fillAll(juce::Colours::transparentBlack);

    auto L = getLayout();
    auto plate = L.plate;

    juce::Random rng(42);

    // Layer 2: Brass/Gold Scratches (Highlights)
    ig.setColour(
        juce::Colour::fromRGB(255, 200, 100).withAlpha(0.15f)); // Brighter
    for (int i = 0; i < 3500; ++i) {                            // Way more
      float y = plate.getY() + rng.nextFloat() * plate.getHeight();
      float x = plate.getX() + rng.nextFloat() * plate.getWidth();
      float w = 5.0f + rng.nextFloat() * 40.0f;
      float h = 0.8f;
      ig.fillRect(x, y, w, h);
    } // Close the 3500 loop here

    // --- TAPE RESIDUE AND SCRATCHY HAIRS ---
    ig.setColour(
        juce::Colour(0xffe0ead5)
            .withAlpha(0.40f));   // Dull whitish residue - even higher opacity
    for (int i = 0; i < 4; ++i) { // 4 tape marks
      float tx = plate.getX() + rng.nextFloat() * (plate.getWidth() - 100);
      float ty = plate.getY() + rng.nextFloat() * (plate.getHeight() - 40);
      float tw = 60.0f + rng.nextFloat() * 60.0f;
      float th = 20.0f + rng.nextFloat() * 15.0f;

      juce::Path tapeBlock;
      tapeBlock.addRectangle(tx, ty, tw, th);
      tapeBlock.applyTransform(juce::AffineTransform::rotation(
          rng.nextFloat() * 0.4f - 0.2f, tx + tw / 2, ty + th / 2));
      ig.fillPath(tapeBlock);

      // glue edges
      ig.setColour(juce::Colour(0xff202020)
                       .withAlpha(0.60f)); // Dark grey sticky edge (no rust)
      ig.strokePath(tapeBlock, juce::PathStrokeType(2.5f));
    }

    // --- HEAVY BORDER AMBIENT OCCLUSION (Dust/Nicotine build up near tolex)
    for (int layer = 0; layer < 5; ++layer) {
      float inset = layer * 4.0f;
      ig.setColour(
          juce::Colour(0xff151515)
              .withAlpha(
                  0.85f -
                  layer *
                      0.12f)); // Pure dark grey/black grime instead of brown
      ig.drawRect(plate.reduced(inset), 8.0f);
    }
  } // Close the cachedPlateTexture block

  // Skin overlays (procedural)
  if (skinIndex == 4 || skinIndex == 5 || skinIndex == 9 || skinIndex == 10 || skinIndex == 11) {
    if (cachedSkinOverlay.isNull() || cachedSkinOverlay.getWidth() != designW ||
        cachedSkinOverlay.getHeight() != designH ||
        cachedSkinIndex != skinIndex) {
      cachedSkinOverlay =
          juce::Image(juce::Image::ARGB, designW, designH, true);
      juce::Graphics ig(cachedSkinOverlay);
      ig.fillAll(juce::Colours::transparentBlack);

      if (skinIndex == 4) {
        juce::Random r(1234);
        ig.setColour(juce::Colours::black.withAlpha(0.08f));
        for (int i = 0; i < 400; ++i) {
          float rx = r.nextFloat() * (float)getWidth();
          float ry = r.nextFloat() * (float)getHeight();
          ig.fillEllipse(rx, ry, r.nextFloat() * 2.5f + 0.5f,
                         r.nextFloat() * 2.5f + 0.5f);
        }
      } else if (skinIndex == 5) {
        juce::Random r(666);

        // Fine Background Spray (Mist)
        ig.setColour(juce::Colour(0x55440000));
        for (int i = 0; i < 600; ++i) {
          float rx = r.nextFloat() * (float)getWidth();
          float ry = r.nextFloat() * (float)getHeight();
          ig.fillEllipse(rx, ry, r.nextFloat() * 1.5f + 0.2f,
                         r.nextFloat() * 1.5f + 0.2f);
        }

        // Splatter Clusters
        for (int i = 0; i < 45; ++i) {
          float impactX = r.nextFloat() * (float)getWidth();
          float impactY = r.nextFloat() * (float)getHeight();

          const bool isFresh = r.nextFloat() > 0.65f;
          const auto bloodCol =
              isFresh ? juce::Colour(0xccaa0000) : juce::Colour(0xbb660000);
          ig.setColour(bloodCol.withAlpha(0.6f + r.nextFloat() * 0.3f));

          float mainSize = r.nextFloat() * 30.0f + 8.0f;
          ig.fillEllipse(impactX - mainSize / 2, impactY - mainSize / 2,
                         mainSize, mainSize * (0.85f + r.nextFloat() * 0.3f));

          int satellites = r.nextInt(6) + 2;
          for (int j = 0; j < satellites; ++j) {
            float angle = r.nextFloat() * juce::MathConstants<float>::twoPi;
            float dist = mainSize * (0.6f + r.nextFloat() * 0.8f);
            float satSize = r.nextFloat() * (mainSize * 0.4f) + 1.0f;
            ig.fillEllipse(impactX + std::cos(angle) * dist - satSize / 2,
                           impactY + std::sin(angle) * dist - satSize / 2,
                           satSize, satSize);
          }

          if (r.nextFloat() > 0.5f) {
            float dripW = mainSize * (0.1f + r.nextFloat() * 0.15f);
            float dripL = mainSize * (0.5f + r.nextFloat() * 3.0f);
            ig.fillRect(impactX - dripW / 2, impactY + mainSize * 0.2f, dripW,
                        dripL);
            ig.fillEllipse(impactX - dripW / 2,
                           impactY + mainSize * 0.2f + dripL - dripW / 2, dripW,
                           dripW);
          }
        }
      } else if (skinIndex == 9) { // Cyberpunk (Grid + Circuit)
          juce::Random r(777);
          ig.setColour(juce::Colour(0xff00ffff).withAlpha(0.05f));
          for (int x = 0; x < designW; x += 40) ig.drawVerticalLine(x, 0.0f, (float)designH);
          for (int y = 0; y < designH; y += 40) ig.drawHorizontalLine(y, 0.0f, (float)designW);
          
          ig.setColour(juce::Colour(0xffff00ff).withAlpha(0.1f));
          for(int i=0; i<15; ++i) {
              float x = r.nextFloat() * designW;
              float y = r.nextFloat() * designH;
              ig.drawRect(x, y, r.nextFloat()*100+20, 2.0f);
              ig.drawRect(x, y, 2.0f, r.nextFloat()*100+20);
          }
      } else if (skinIndex == 10) { // Ice (Crystal/Frost)
          juce::Random r(1010);
          ig.setColour(juce::Colours::white.withAlpha(0.2f));
          for(int i=0; i<200; ++i) {
              float x = r.nextFloat() * designW;
              float y = r.nextFloat() * designH;
              float size = r.nextFloat() * 12.0f;
              ig.fillEllipse(x, y, size, size);
          }
          ig.setColour(juce::Colours::cyan.withAlpha(0.15f));
          ig.drawRect(juce::Rectangle<int>(0, 0, designW, designH), 40.0f); 
      } else if (skinIndex == 11) { // Sahara (Sand/Rust)
          juce::Random r(999);
          ig.setColour(juce::Colour(0xff3e2723).withAlpha(0.15f));
          for (int i = 0; i < 3000; ++i) {
              ig.fillRect((int)(r.nextFloat() * designW), (int)(r.nextFloat() * designH), 1, 1);
          }
          ig.setColour(juce::Colour(0xff795548).withAlpha(0.1f));
          for (int i = 0; i < 40; ++i) {
              ig.fillEllipse(r.nextFloat()*designW, r.nextFloat()*designH, r.nextFloat()*120+60, r.nextFloat()*40+10);
          }
      }
      cachedSkinIndex = skinIndex;
    }
  } else {
    // Clear overlay when not needed
    cachedSkinOverlay = juce::Image();
  }
  cachedSkinIndex = skinIndex;
}

// This method now only renders static content to the CACHE
void FunkyMooseAudioProcessorEditor::updateStaticBackground() {
  if (designW <= 0 || designH <= 0)
    return;

  cachedContentBackground =
      juce::Image(juce::Image::ARGB, designW, designH, true);
  juce::Graphics g(cachedContentBackground);

  const auto L = getLayout();
  const juce::Colour kBg = currentPalette.background;
  const juce::Colour kPanelTop = currentPalette.panel.brighter(0.08f);
  const juce::Colour kPanelBot = currentPalette.plate;
  const juce::Colour kCyan = currentPalette.accent;
  const juce::Colour kAmber = currentPalette.secondaryAccent;
  const juce::Colour kText = currentPalette.labelText;
  const juce::Colour kMuted = currentPalette.labelText.withAlpha(0.88f);

  // 1. Anodized brushed aluminum chassis background
  auto full = juce::Rectangle<float>(0.0f, 0.0f, (float)designW, (float)designH);
  juce::ColourGradient chassisGrad(juce::Colour(0xff101212), 0.0f, 0.0f,
                                   kBg, 0.0f, (float)designH, false);
  g.setGradientFill(chassisGrad);
  g.fillRect(full);

  // Subtle horizontal brushed-metal micro-grain
  for (int y = 0; y < designH; y += 2) {
    g.setColour(juce::Colours::white.withAlpha((y % 4 == 0) ? 0.014f : 0.005f));
    g.fillRect(0, y, designW, 1);
  }

  // Soft top-down studio key light
  juce::ColourGradient studioLight(juce::Colours::white.withAlpha(0.055f),
                                   full.getCentreX(), 0.0f,
                                   juce::Colours::transparentWhite,
                                   full.getCentreX(), full.getHeight() * 0.55f,
                                   false);
  g.setGradientFill(studioLight);
  g.fillRect(full);

  // Coloured light spill belongs to the static chassis, never an animated blur.
  juce::ColourGradient coolSpill(kCyan.withAlpha(0.065f),
      full.getX(), full.getY(), juce::Colours::transparentBlack,
      full.getWidth() * 0.6f, full.getHeight() * 0.75f, true);
  g.setGradientFill(coolSpill);
  g.fillRect(full);
  juce::ColourGradient warmSpill(kAmber.withAlpha(0.045f),
      full.getRight(), full.getHeight() * 0.25f,
      juce::Colours::transparentBlack, full.getWidth() * 0.45f,
      full.getBottom(), true);
  g.setGradientFill(warmSpill);
  g.fillRect(full);

  // Outer chamfered chassis rim
  g.setColour(juce::Colours::white.withAlpha(0.10f));
  g.drawRoundedRectangle(full.reduced(1.5f), 12.0f, 1.5f);
  g.setColour(juce::Colours::black.withAlpha(0.85f));
  g.drawRoundedRectangle(full.reduced(0.5f), 12.0f, 1.2f);

  // Helper: Draw a raised 3D milled anodized aluminum bay
  auto drawBay = [&](juce::Rectangle<float> r, const juce::String &title,
                     juce::Colour dotCol) {
    const float rad = 12.0f;
    // Ambient cast shadow
    juce::Path p;
    p.addRoundedRectangle(r, rad);
    juce::DropShadow ds(juce::Colours::black.withAlpha(0.78f), 12, {3, 6});
    ds.drawForPath(g, p);

    HardwareSurface::brushedMetal(g, r, kPanelTop, kPanelBot, (int)r.getY());
    // Wide bevel catches the key light; the inner lip falls back into shadow.
    juce::ColourGradient bevel(juce::Colours::white.withAlpha(0.38f),
        r.getX(), r.getY(), juce::Colours::black.withAlpha(0.9f),
        r.getRight(), r.getBottom(), false);
    g.setGradientFill(bevel);
    g.drawRoundedRectangle(r.reduced(2.5f), rad - 1.0f, 3.5f);
    // Directional undercut makes the plate thickness readable without a glow.
    g.setColour(juce::Colours::black.withAlpha(0.95f));
    g.drawLine(r.getX() + rad, r.getBottom() - 2.0f,
               r.getRight() - rad, r.getBottom() - 2.0f, 3.0f);
    // Two nested milled bevels give the plate a visible thickness.
    g.setColour(juce::Colour(0xff090b0c));
    g.drawRoundedRectangle(r.reduced(0.8f), rad, 2.5f);
    g.setColour(juce::Colours::white.withAlpha(0.055f));
    g.drawRoundedRectangle(r.reduced(3.5f), rad - 2, 0.8f);
    g.setColour(juce::Colours::black.withAlpha(0.8f));
    g.drawRoundedRectangle(r.reduced(5.0f), rad - 3, 1.3f);
    g.setColour(juce::Colours::white.withAlpha(0.28f));
    g.drawLine(r.getX() + rad, r.getY() + 3, r.getRight() - rad, r.getY() + 3, 1.2f);
    HardwareSurface::screw(g, r.getX() + 17, r.getY() + 18);
    HardwareSurface::screw(g, r.getX() + 17, r.getBottom() - 17);
    HardwareSurface::screw(g, r.getRight() - 17, r.getBottom() - 17);

    // Subtle header divider & title
    if (title.isNotEmpty()) {
      const float titleY = r.getY() + 8.0f;
      const float dotX = r.getX() + 39.0f;
      const float dotY = titleY + 11.0f;
      g.setColour(dotCol.withAlpha(0.24f));
      g.fillRoundedRectangle(dotX - 6.0f, dotY - 13.0f, 12.0f, 26.0f, 3.0f);
      g.setColour(dotCol);
      g.fillRoundedRectangle(dotX - 2.0f, dotY - 10.0f, 4.0f, 20.0f, 1.5f);

      g.setFont(juce::FontOptions(22.0f, juce::Font::bold));
      g.setColour(kText);
      g.drawText(title,
                 juce::Rectangle<float>(r.getX() + 52.0f, titleY - 1.0f, 260.0f, 30.0f),
                 juce::Justification::centredLeft, false);

      g.setColour(juce::Colours::white.withAlpha(0.025f));
      g.drawLine(r.getX() + 14.0f, r.getY() + 50.0f,
                 r.getRight() - 14.0f, r.getY() + 50.0f, 1.0f);
    }
  };

  // Helper: Draw a recessed smoked-glass well
  auto drawRecessedWell = [&](juce::Rectangle<float> r, float rad) {
    juce::ColourGradient wellGrad(juce::Colour(0xff07090d), r.getX(), r.getY(),
                                  juce::Colour(0xff10141c), r.getX(), r.getBottom(),
                                  false);
    g.setGradientFill(wellGrad);
    g.fillRoundedRectangle(r, rad);
    g.setColour(juce::Colours::black.withAlpha(0.90f));
    g.drawRoundedRectangle(r.reduced(0.5f), rad, 1.6f);
    g.setColour(juce::Colours::white.withAlpha(0.09f));
    g.drawLine(r.getX() + rad, r.getBottom() - 0.8f,
               r.getRight() - rad, r.getBottom() - 0.8f, 1.0f);
    g.setColour(juce::Colour(0xff444b49));
    g.drawRoundedRectangle(r.expanded(3.0f), rad + 2, 1.5f);
    juce::ColourGradient glassRim(juce::Colours::black,
        r.getX(), r.getY(), juce::Colours::white.withAlpha(0.25f),
        r.getX(), r.getBottom(), false);
    g.setGradientFill(glassRim);
    g.drawRoundedRectangle(r.expanded(1.0f), rad + 1.0f, 2.0f);
    g.setColour(juce::Colours::black.withAlpha(0.85f));
    g.drawRoundedRectangle(r.reduced(3.5f), rad - 2, 3.0f);
    // Faint glass sheen
    juce::ColourGradient sheen(juce::Colours::white.withAlpha(0.055f),
                               r.getX(), r.getY(),
                               juce::Colours::transparentWhite,
                               r.getX(), r.getCentreY(), false);
    g.setGradientFill(sheen);
    g.fillRoundedRectangle(r.reduced(1.0f).withHeight(r.getHeight() * 0.45f),
                           rad - 1.0f);
  };

  // 2. Top Header Bar
  {
    juce::ColourGradient hdrGrad(juce::Colour(0xff1a202b), L.topBar.getX(), L.topBar.getY(),
                                 juce::Colour(0xff11151d), L.topBar.getX(), L.topBar.getBottom(), false);
    g.setGradientFill(hdrGrad);
    HardwareSurface::brushedMetal(g, L.topBar, currentPalette.panel, currentPalette.plate, 91);
    g.setColour(juce::Colour(0xff2c3444));
    g.drawRoundedRectangle(L.topBar.reduced(0.5f), 10.0f, 1.0f);
    g.setColour(juce::Colours::white.withAlpha(0.08f));
    g.drawLine(L.topBar.getX() + 12.0f, L.topBar.getY() + 1.0f,
               L.topBar.getRight() - 12.0f, L.topBar.getY() + 1.0f, 1.0f);

    // Brand Wordmark right next to compact Elch badge
    const float bx = L.elchArea.getRight() + 16.0f;
    g.setFont(juce::FontOptions(44.0f, juce::Font::bold));
    g.setColour(kCyan);
    g.drawText("FUNKY", juce::Rectangle<float>(bx, L.topBar.getY() + 8.0f, 166.0f, 44.0f),
               juce::Justification::centredLeft, false);
    g.setColour(kText);
    g.drawText("MOOSE", juce::Rectangle<float>(bx + 164.0f, L.topBar.getY() + 8.0f, 210.0f, 44.0f),
               juce::Justification::centredLeft, false);
    g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
    g.setColour(kMuted);
    g.drawText(juce::String(processor.getGenreSkin() >= 0
                   ? Skins::genreName(processor.getGenreSkin()) : "BASS STRATEGY")
                   + "  |  v" + JucePlugin_VersionString,
               juce::Rectangle<float>(bx + 1.0f, L.topBar.getY() + 48.0f, 300.0f, 24.0f),
               juce::Justification::centredLeft, false);
  }

  // 3. Recessed Signal-Flow Chain Strip
  drawRecessedWell(L.chainBar, 9.0f);

  // 4. Main Module Bays
  drawBay(L.amp, "AMP", kAmber);
  drawBay(L.cab, "CABINET / IR", kCyan);
  drawBay(L.comp, "COMPRESSOR", kCyan);
  drawBay(L.fxSlots[0], "OCTAVER", kAmber);
  drawBay(L.fxSlots[1], "ENVELOPE", kCyan);
  drawBay(L.fxSlots[2], "PHASER", kAmber);
  drawBay(L.fxSlots[3], "CHORUS", kCyan);

  // Bottom Master Bar Bay
  drawBay(L.master, "", kAmber);
  for (const float x : {L.master.getX() + 565.0f, L.master.getRight() - 565.0f}) {
    g.setColour(juce::Colours::black.withAlpha(0.85f));
    g.drawLine(x, L.master.getY() + 40, x, L.master.getBottom() - 28, 2.0f);
    g.setColour(juce::Colours::white.withAlpha(0.22f));
    g.drawLine(x + 2, L.master.getY() + 40, x + 2, L.master.getBottom() - 28, 1.0f);
  }

  // Recessed Cabinet Curve Screen
  {
    auto screen = juce::Rectangle<float>(L.cab.getX() + 18.0f, L.cab.getY() + 54.0f,
                                         L.cab.getWidth() - 180.0f, L.cab.getHeight() - 128.0f);
    drawRecessedWell(screen, 8.0f);
    // Subtle EQ grid lines
    g.setColour(juce::Colours::white.withAlpha(0.06f));
    for (int i = 1; i < 4; ++i) {
      float gx = screen.getX() + screen.getWidth() * ((float)i / 4.0f);
      g.drawLine(gx, screen.getY() + 6.0f, gx, screen.getBottom() - 6.0f, 1.0f);
    }
    g.drawLine(screen.getX() + 8.0f, screen.getCentreY(),
               screen.getRight() - 8.0f, screen.getCentreY(), 1.0f);
  }

  // 5. Crisp Under-Knob & Under-Switch Labels
  auto drawUnder = [&](juce::Component &comp, const juce::String &txt, float dy = 3.0f, float w = 130.0f) {
    if (!comp.isVisible())
      return;
    auto b = comp.getBounds().toFloat();
    g.setFont(juce::FontOptions(21.0f, juce::Font::bold));
    g.setColour(juce::Colours::black.withAlpha(0.65f));
    g.drawText(txt, juce::Rectangle<float>(b.getCentreX() - w * 0.5f, b.getBottom() + dy + 1.0f, w, 28.0f),
               juce::Justification::centred, false);
    g.setColour(kMuted);
    g.drawText(txt, juce::Rectangle<float>(b.getCentreX() - w * 0.5f, b.getBottom() + dy, w, 28.0f),
               juce::Justification::centred, false);
  };

  // AMP labels
  drawUnder(gainKnob, "GAIN", 4.0f);
  drawUnder(bassKnob, "BASS", 4.0f);
  drawUnder(midKnob, "MID", 4.0f);
  drawUnder(trebleKnob, "TREBLE", 4.0f);
  drawUnder(volumeKnob, "VOLUME", 4.0f);
  drawUnder(sagKnob, "SAG", 2.0f, 64.0f);
  drawUnder(lowCutToggle, "LOW CUT", 1.0f, 84.0f);
  drawUnder(tubeToggle, "TUBE", 1.0f, 64.0f);
  drawUnder(slapToggle, "SLAP", 1.0f, 64.0f);
  drawUnder(autoGateToggle, "GATE", 1.0f, 64.0f);

  // CAB label
  drawUnder(irMixKnob, "IR MIX", 4.0f, 96.0f);

  // COMPRESSOR labels
  drawUnder(compInKnob, "INPUT", 4.0f);
  drawUnder(compThreshKnob, "THRESH", 4.0f);
  drawUnder(compMakeKnob, "MAKEUP", 4.0f);
  drawUnder(compAtkKnob, "ATTACK", 4.0f);
  drawUnder(compRelKnob, "RELEASE", 4.0f);
  drawUnder(compMixKnob, "DRY/WET", 4.0f);
  drawUnder(compGr, "GR", 4.0f, 44.0f);
  drawUnder(ratioBox, "RATIO", 3.0f, 96.0f);

  // FX labels
  drawUnder(oct1Knob, "-1 OCT", 4.0f);
  drawUnder(oct2Knob, "+1 OCT", 4.0f);
  drawUnder(octMixKnob, "MIX", 4.0f);
  drawUnder(envAtkKnob, "ATTACK", 4.0f);
  drawUnder(envDecKnob, "DECAY", 4.0f);
  drawUnder(envRangeKnob, "RANGE", 4.0f);
  drawUnder(phRateKnob, "RATE", 4.0f);
  drawUnder(phColKnob, "COLOUR", 4.0f);
  drawUnder(phMixKnob, "MIX", 4.0f);
  drawUnder(chRateKnob, "RATE", 4.0f);
  drawUnder(chDepthKnob, "DEPTH", 4.0f);
  drawUnder(chMixKnob, "MIX", 4.0f);
  drawUnder(chCrossoverKnob, "X-OVER", 4.0f);

  // Bottom Master Bar labels
  drawUnder(thicknessKnob, "THICK", 4.0f, 80.0f);
  drawUnder(monoMakerKnob, "MONO", 4.0f, 72.0f);
  drawUnder(mixKnob, "DI / AMP", 4.0f, 110.0f);
  drawUnder(outKnob, "MASTER", 4.0f, 110.0f);
  drawUnder(mojoLoKnob, "MOJO LO", 4.0f, 84.0f);
  drawUnder(mojoHiKnob, "MOJO HI", 4.0f, 84.0f);

  // Meter labels OUTSIDE the LED bars (ZERO overlap!)
  auto drawMeterCaption = [&](juce::Component &m, const juce::String &title) {
    auto b = m.getBounds().toFloat();
    g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
    g.setColour(kMuted);
    g.drawText(title, juce::Rectangle<float>(b.getX(), b.getY() - 28.0f, 100.0f, 26.0f),
               juce::Justification::centredLeft, false);
    const char *ticks[5] = {"-60", "-45", "-30", "-15", "0"};
    g.setFont(juce::FontOptions(18.0f, juce::Font::plain));
    for (int i = 0; i < 5; ++i) {
      float fx = b.getX() + b.getWidth() * ((float)i / 4.0f);
      auto just = (i == 0) ? juce::Justification::centredLeft
                           : (i == 4 ? juce::Justification::centredRight
                                     : juce::Justification::centred);
      g.drawText(ticks[i], juce::Rectangle<float>(fx - 18.0f, b.getBottom() + 4.0f, 36.0f, 14.0f),
                 just, false);
    }
  };
  drawMeterCaption(inVu, "INPUT");
  drawMeterCaption(outVu, "OUTPUT");


}

void FunkyMooseAudioProcessorEditor::updateGlowCaches() {
  auto L = getLayout();

  // Master Glow (Soft bloom)
  {
    float size = 120.0f;
    cachedMasterGlow =
        juce::Image(juce::Image::ARGB, (int)size, (int)size, true);
    juce::Graphics ig(cachedMasterGlow);
    juce::Rectangle<float> r(0, 0, size, size);
    juce::Point<float> center(size / 2.0f, size / 2.0f);

    for (float expand = 6.0f; expand <= 28.0f; expand += 5.5f) {
      float alpha = 1.0f / (expand * 0.35f);
      ig.setColour(juce::Colours::white.withAlpha(alpha));
      ig.fillEllipse(juce::Rectangle<float>(0, 0, expand * 2.0f, expand * 2.0f)
                         .withCentre(center));
    }
  }

  // FX Glow (Soft rounded rect)
  {
    auto fxRect = L.fxSlots[0].reduced(4.0f);
    float fxW = fxRect.getWidth();
    float fxH = fxRect.getHeight();
    float margin = 12.0f;
    cachedFxGlow = juce::Image(juce::Image::ARGB, (int)(fxW + margin * 2.0f),
                               (int)(fxH + margin * 2.0f), true);
    juce::Graphics ig(cachedFxGlow);
    juce::Rectangle<float> r(margin, margin, fxW, fxH);

    for (float expand = 1.0f; expand <= 6.0f; expand += 1.5f) {
      float alpha = 1.0f / expand;
      ig.setColour(juce::Colours::white.withAlpha(alpha));
      ig.drawRoundedRectangle(r.expanded(expand), 10.0f + expand * 0.5f, 1.5f);
    }
  }
}

void FunkyMooseAudioProcessorEditor::paintContent(juce::Graphics &g) {
  if (cachedContentBackground.isNull() || !cachedContentBackground.isValid()) {
    updateStaticBackground();
  }
  if (cachedContentBackground.isValid())
    g.drawImageAt(cachedContentBackground, 0, 0);

  const auto L = getLayout();
  const juce::Colour kCyan = currentPalette.accent;
  const juce::Colour kAmber = currentPalette.secondaryAccent;

  // 1. Live Signal-Flow Chain Strip
  {
    struct ChainNode {
      const char *name;
      bool active;
      bool amber;
    };
    const int cabIdx = (int)processor.apvts.getRawParameterValue("cabType")->load();
    const ChainNode nodes[] = {
        {"IN", true, false},
        {"GATE", autoGateToggle.getToggleState(), false},
        {"COMP", compOn.getToggleState(), false},
        {"OCT", octOn.getToggleState(), true},
        {"ENV", envOn.getToggleState(), false},
        {"AMP", ampOnToggle.getToggleState(), true},
        {"PHASER", phaserOn.getToggleState(), true},
        {"CHORUS", chorusOn.getToggleState(), false},
        {cabIdx == 0 ? "CAB OFF" : (cabIdx == 1 ? "CAB 4x10" : (cabIdx == 2 ? "CAB 1x15" : "USER IR")),
         cabIdx != 0, false},
        {"OUT", masterOn.getToggleState(), false},
    };
    constexpr int count = 10;
    const float padX = 28.0f;
    const float totalW = L.chainBar.getWidth() - padX * 2.0f;
    const float arrowW = 28.0f;
    const float chipW = (totalW - arrowW * (count - 1)) / (float)count;
    const float chipH = 30.0f;
    const float cy = L.chainBar.getCentreY();
    float cx = L.chainBar.getX() + padX;

    g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
    for (int i = 0; i < count; ++i) {
      const auto &n = nodes[i];
      const juce::Rectangle<float> chip(cx, cy - chipH * 0.5f, chipW, chipH);
      const juce::Colour c = n.amber ? kAmber : kCyan;

      if (n.active) {
        g.setColour(c.withAlpha(0.14f));
        g.fillRoundedRectangle(chip, 7.0f);
        g.setColour(c.withAlpha(0.75f));
        g.drawRoundedRectangle(chip, 7.0f, 1.2f);
        g.setColour(juce::Colours::white.withAlpha(0.95f));
      } else {
        g.setColour(juce::Colour(0xff141820));
        g.fillRoundedRectangle(chip, 7.0f);
        g.setColour(juce::Colour(0xff2c3444));
        g.drawRoundedRectangle(chip, 7.0f, 1.0f);
        g.setColour(juce::Colour(0xff6b7588));
      }
      g.drawText(n.name, chip, juce::Justification::centred, false);

      if (i < count - 1) {
        const float ax1 = chip.getRight() + 5.0f;
        const float ax2 = chip.getRight() + arrowW - 5.0f;
        g.setColour(n.active ? c.withAlpha(0.65f) : juce::Colour(0xff394252));
        g.drawLine(ax1, cy, ax2, cy, 1.5f);
        g.drawLine(ax2 - 4.0f, cy - 3.5f, ax2, cy, 1.5f);
        g.drawLine(ax2 - 4.0f, cy + 3.5f, ax2, cy, 1.5f);
      }
      cx += chipW + arrowW;
    }
  }

  // 2. Live Cabinet Frequency Curve inside recessed screen
  {
    const auto screen = juce::Rectangle<float>(L.cab.getX() + 18.0f, L.cab.getY() + 54.0f,
                                               L.cab.getWidth() - 180.0f, L.cab.getHeight() - 128.0f)
                            .reduced(10.0f, 14.0f);
    const int cabIdx = (int)processor.apvts.getRawParameterValue("cabType")->load();
    juce::Path curve;
    const int steps = 48;
    for (int i = 0; i <= steps; ++i) {
      const float t = (float)i / (float)steps;
      float yNorm = 0.5f;
      if (cabIdx == 1) { // 4x10 punchy
        yNorm = 0.85f - 0.58f * std::exp(-std::pow((t - 0.24f) / 0.16f, 2.0f))
                - 0.36f * std::exp(-std::pow((t - 0.72f) / 0.22f, 2.0f));
      } else if (cabIdx == 2) { // 1x15 warm sub
        yNorm = 0.82f - 0.64f * std::exp(-std::pow((t - 0.20f) / 0.18f, 2.0f))
                - 0.18f * std::exp(-std::pow((t - 0.55f) / 0.24f, 2.0f));
      } else if (cabIdx == 3) { // User IR
        yNorm = 0.80f - 0.52f * std::exp(-std::pow((t - 0.28f) / 0.15f, 2.0f))
                - 0.48f * std::exp(-std::pow((t - 0.68f) / 0.14f, 2.0f));
      } else { // OFF flat DI
        yNorm = 0.50f;
      }
      const float px = screen.getX() + t * screen.getWidth();
      const float py = screen.getY() + juce::jlimit(0.06f, 0.94f, yNorm) * screen.getHeight();
      if (i == 0)
        curve.startNewSubPath(px, py);
      else
        curve.lineTo(px, py);
    }

    juce::ColourGradient strokeGrad(kCyan, screen.getX(), screen.getCentreY(),
                                    kAmber, screen.getRight(), screen.getCentreY(), false);
    g.setGradientFill(strokeGrad);
    g.strokePath(curve, juce::PathStrokeType(2.8f, juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));
    g.setColour(kCyan.withAlpha(0.18f));
    g.strokePath(curve, juce::PathStrokeType(7.5f, juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));
  }

  // 3. Subtle Tube Sat reactive LED in AMP panel
  {
    const float vis = juce::jlimit(0.0f, 1.0f, tubeSatVisual * 3.0f);
    if (vis > 0.03f) {
      const auto b = tubeToggle.getBounds().toFloat();
      const juce::Colour glowCol = kAmber.interpolatedWith(kCyan, vis * 0.35f);
      g.setColour(glowCol.withAlpha(0.28f * vis));
      g.fillEllipse(b.withSizeKeepingCentre(28.0f, 28.0f));
    }
  }
}

void FunkyMooseAudioProcessorEditor::resized() {
  auto area = getLocalBounds().toFloat();

  if (area.isEmpty())
    return;

  processor.setLastEditorSize(getWidth(), getHeight());

  const float sx = area.getWidth() / (float)designW;
  const float sy = area.getHeight() / (float)designH;
  const float s = std::min(sx, sy);

  content.setTransform(juce::AffineTransform::scale(s));

  const int cw = (int)std::round(designW * s);
  const int ch = (int)std::round(designH * s);

  content.setTopLeftPosition((getWidth() - cw) / 2, (getHeight() - ch) / 2);

  content.setSize(designW, designH);

  // Ensure background is valid for new size/scale
  if (cachedContentBackground.isNull() ||
      cachedContentBackground.getWidth() != designW ||
      cachedContentBackground.getHeight() != designH) {
    updateStaticBackground();
  }

  overlayComp.setBounds(0, 0, designW, designH);
  elch.toFront(false);
}

void FunkyMooseAudioProcessorEditor::drawLabel(
    juce::Graphics &g, juce::Rectangle<float> r, const juce::String &text,
    float size, juce::Justification just, bool isTopRow) const {
  // Snap to pixel grid for crispness
  r = r.withPosition(std::round(r.getX()), std::round(r.getY()))
          .withSize(std::round(r.getWidth()), std::round(r.getHeight()));

  juce::Font font(size, juce::Font::bold);
  font.setHorizontalScale(1.03f); // Subtle tracking for premium feel
  g.setFont(font);

  // --- PREMIUM 3D TEXT EFFECT ---

  // 1. Core Deep Shadow (The depth)
  g.setColour(juce::Colours::black.withAlpha(0.65f));
  g.drawFittedText(text, r.translated(1.5f, 1.8f).toNearestInt(), just, 1,
                   0.9f);

  // 2. Mid Shadow (Softening the transition)
  g.setColour(juce::Colours::black.withAlpha(0.35f));
  g.drawFittedText(text, r.translated(0.8f, 1.0f).toNearestInt(), just, 1,
                   0.9f);

  // 3. Bottom Catch-Light (Embossed edge)
  g.setColour(juce::Colours::white.withAlpha(isTopRow ? 0.35f : 0.18f));
  g.drawFittedText(text, r.translated(0.0f, 1.0f).toNearestInt(), just, 1,
                   0.9f);

  // 4. Main Text Layer
  // Top row is pure White, others Steel Silver
  g.setColour(isTopRow ? juce::Colours::white : juce::Colour(0xffcfc5b0));
  g.drawFittedText(text, r.toNearestInt(), just, 1, 0.9f);
}

FunkyMooseAudioProcessorEditor::LayoutRects
FunkyMooseAudioProcessorEditor::getLayout() const {
  LayoutRects L;

  const float M = 24.0f;
  const float G = 16.0f;
  L.plate = juce::Rectangle<float>(M, M, (float)designW - 2.0f * M,
                                   (float)designH - 2.0f * M);
  auto work = L.plate;

  // 1. Slim Top Header Bar
  L.topBar = work.removeFromTop(76.0f);
  work.removeFromTop(12.0f);
  L.elchArea = juce::Rectangle<float>(L.topBar.getX() + 10.0f, L.topBar.getY() + 6.0f,
                                      90.0f, 64.0f);

  // 2. Horizontal Signal-Flow Chain Strip
  L.chainBar = work.removeFromTop(52.0f);
  work.removeFromTop(14.0f);

  // 3. Bottom Master Bar (clean full width)
  L.master = work.removeFromBottom(146.0f);
  work.removeFromBottom(14.0f);
  L.meter = juce::Rectangle<float>(L.master.getX() + 24.0f, L.master.getY() + 44.0f,
                                   520.0f, 38.0f);
  L.outVuArea = juce::Rectangle<float>(L.master.getRight() - 544.0f, L.master.getY() + 44.0f,
                                       520.0f, 38.0f);

  // 4. Main Center Rows (3 balanced rows)
  const float row1H = std::floor(work.getHeight() * 0.37f);
  const float row2H = std::floor(work.getHeight() * 0.32f);
  auto row1 = work.removeFromTop(row1H);
  work.removeFromTop(G);
  auto row2 = work.removeFromTop(row2H);
  work.removeFromTop(G);
  auto row3 = work;

  // Row 1: AMP (60%) | CABINET / IR (40%)
  const float wAmp = std::floor((row1.getWidth() - G) * 0.60f);
  L.amp = row1.removeFromLeft(wAmp);
  row1.removeFromLeft(G);
  L.cab = row1;

  // Row 2: Full-width COMPRESSOR
  L.comp = row2;

  // Row 3: Full-width 4-column FX Rack (OCTAVER | ENVELOPE | PHASER | CHORUS)
  L.fx = row3;
  const float cellW = std::floor((row3.getWidth() - 3.0f * G) / 4.0f);
  auto rFx = row3;
  for (int i = 0; i < 4; ++i) {
    L.fxSlots[(size_t)i] = (i < 3) ? rFx.removeFromLeft(cellW) : rFx;
    if (i < 3)
      rFx.removeFromLeft(G);
  }

  return L;
}

void FunkyMooseAudioProcessorEditor::layoutContent() {
  const auto L = getLayout();

  // Primary performance controls above a quieter row of utilities.
  float rx = L.topBar.getRight() - 16.0f;
  auto placeRight = [&](juce::Component &c, float w, float y, float h) {
    rx -= w;
    c.setBounds((int)rx, (int)y, (int)w, (int)h);
    rx -= 10.0f;
  };
  const float primaryY = L.topBar.getY() + 4.0f;
  placeRight(savePresetButton, 92.0f, primaryY, 36.0f);
  placeRight(presetSelector, 460.0f, primaryY, 36.0f);
  placeRight(processingModeButton, 240.0f, primaryY, 36.0f);
  rx = L.topBar.getRight() - 16.0f;
  const float utilityY = L.topBar.getY() + 44.0f;
  auto utility = [&](juce::Component &c, float w) {
    c.getProperties().set("secondaryControl", true);
    placeRight(c, w, utilityY, 28.0f);
  };
  utility(openFolderButton, 84.0f);
  utility(statsHUD, 138.0f);
  utility(toggleTooltips, 96.0f);
  utility(monoInputButton, 96.0f);
  utility(midiLearnBtn, 128.0f);
  utility(midiIndicator, 24.0f);
  utility(tunerToggle, 116.0f);
  utility(skinButton, 184.0f);
  utility(soundButton,210.f);

  elch.setBounds(L.elchArea.toNearestInt());
  elch.toFront(false);

  // --- 2. Modules ---
  layoutAmp(L.amp);
  layoutComp(L.comp);
  layoutFx(L.fx);
  layoutMaster(L.master);

  // --- 3. Bottom Meters (Clean, Zero Overlap) ---
  inVu.setBounds(L.meter.toNearestInt());
  tunerOverlay->setBounds(L.meter.toNearestInt());
  outVu.setBounds(L.outVuArea.toNearestInt());

  // --- 4. Module Power Toggles ---
  auto placePower = [&](juce::ToggleButton &t, juce::Rectangle<float> box) {
    t.setBounds((int)(box.getRight() - 96.0f), (int)(box.getY() + 6.0f), 84, 40);
  };
  placePower(ampOnToggle, L.amp);
  placePower(compOn, L.comp);
  placePower(octOn, L.fxSlots[0]);
  placePower(envOn, L.fxSlots[1]);
  placePower(phaserOn, L.fxSlots[2]);
  placePower(chorusOn, L.fxSlots[3]);
  placePower(masterOn, L.master);

  ampAutoGainToggle.setBounds((int)(L.amp.getRight() - 184.0f), (int)(L.amp.getY() + 6.0f), 80, 40);
  compAutoMakeupToggle.setBounds((int)(L.comp.getRight() - 184.0f), (int)(L.comp.getY() + 6.0f), 80, 40);
  fxParallelToggle.setBounds((int)(L.fxSlots[3].getRight() - 184.0f), (int)(L.fxSlots[3].getY() + 6.0f), 80, 40);
  autoGainToggle.setVisible(false);

  // CAB controls inside right panel
  const float cabCtrlX = L.cab.getRight() - 150.0f;
  auto choices = juce::Rectangle<float>(L.cab.getX() + 18.0f,
      L.cab.getBottom() - 58.0f, L.cab.getWidth() - 180.0f, 32.0f);
  const auto choiceWidth = choices.getWidth() / (float)cabChoices.size();
  for (auto& choice : cabChoices)
    choice.setBounds(choices.removeFromLeft(choiceWidth).reduced(2.0f, 0).toNearestInt());
  loadIRButton.setBounds((int)cabCtrlX, (int)(L.cab.getBottom() - 58.0f), 126, 32);
  irMixKnob.setBounds((int)(cabCtrlX + 13.0f), (int)(L.cab.getY() + 66.0f), 100, 100);

  for (auto *c : {static_cast<juce::Component *>(&presetSelector),
                  static_cast<juce::Component *>(&savePresetButton),
                  static_cast<juce::Component *>(&openFolderButton),
                  static_cast<juce::Component *>(&toggleTooltips),
                  static_cast<juce::Component *>(&statsHUD),
                  static_cast<juce::Component *>(&midiLearnBtn),
                  static_cast<juce::Component *>(&skinButton),
                  static_cast<juce::Component *>(&processingModeButton),
                  static_cast<juce::Component *>(&midiIndicator),
                  static_cast<juce::Component *>(&monoInputButton),
                  static_cast<juce::Component *>(&tunerToggle)}) {
    c->toFront(false);
  }
}

void FunkyMooseAudioProcessorEditor::layoutAmp(const juce::Rectangle<float> &r) {
  const float k = 124.0f;
  const float gap = juce::jlimit(24.0f, 70.0f, (r.getWidth() - 120.0f - k * 5.0f) / 4.0f);
  const float totalW = k * 5.0f + gap * 4.0f;
  float x = r.getCentreX() - totalW * 0.5f;
  const float y = r.getY() + 56.0f;

  for (auto *knob : {&gainKnob, &bassKnob, &midKnob, &trebleKnob, &volumeKnob}) {
    knob->setBounds((int)std::round(x), (int)std::round(y), (int)k, (int)k);
    x += k + gap;
  }

  // Bottom switch row inside AMP
  const float swY = r.getBottom() - 76.0f;
  sagKnob.setBounds((int)(r.getX() + 42.0f), (int)(swY - 12.0f), 54, 54);
  const float swW = 88.0f;
  const float swH = 40.0f;
  const float startX = r.getCentreX() - (swW * 4.0f + 56.0f * 3.0f) * 0.5f + 24.0f;
  lowCutToggle.setBounds((int)startX, (int)swY, (int)swW, (int)swH);
  tubeToggle.setBounds((int)(startX + (swW + 56.0f) * 1.0f), (int)swY, (int)swW, (int)swH);
  slapToggle.setBounds((int)(startX + (swW + 56.0f) * 2.0f), (int)swY, (int)swW, (int)swH);
  autoGateToggle.setBounds((int)(startX + (swW + 56.0f) * 3.0f), (int)swY, (int)swW, (int)swH);
}

void FunkyMooseAudioProcessorEditor::layoutComp(const juce::Rectangle<float> &r) {
  // Recessed vertical GR Meter on the left
  compGr.setBounds((int)(r.getX() + 26.0f), (int)(r.getY() + 52.0f), 32,
                   (int)(r.getHeight() - 88.0f));

  // Evenly distribute 6 large knobs across the full Compressor width
  const float k = 118.0f;
  const float leftX = r.getX() + 92.0f;
  const float rightEdge = r.getRight() - 210.0f;
  const float availW = rightEdge - leftX;
  const float gap = juce::jlimit(24.0f, 180.0f, (availW - k * 6.0f) / 5.0f);
  float x = leftX;
  const float y = r.getY() + 60.0f;

  for (auto *knob : {&compInKnob, &compThreshKnob, &compMakeKnob,
                     &compAtkKnob, &compRelKnob, &compMixKnob}) {
    knob->setBounds((int)std::round(x), (int)std::round(y), (int)k, (int)k);
    x += k + gap;
  }

  // Ratio + Punch on the right
  const float rightX = r.getRight() - 168.0f;
  ratioBox.setBounds((int)rightX, (int)(r.getY() + 72.0f), 124, 34);
  punchButton.setBounds((int)rightX, (int)(r.getY() + 134.0f), 124, 34);
}

void FunkyMooseAudioProcessorEditor::layoutFx(const juce::Rectangle<float> &) {
  const auto L = getLayout();

  auto layout3 = [&](juce::Rectangle<float> area, juce::Component &a,
                     juce::Component &b, juce::Component &c) {
    const float k = 102.0f;
    const float gap = juce::jlimit(16.0f, 44.0f, (area.getWidth() - 48.0f - k * 3.0f) / 2.0f);
    const float totalW = k * 3.0f + gap * 2.0f;
    float x = area.getCentreX() - totalW * 0.5f;
    const float y = area.getY() + 68.0f;
    a.setBounds((int)x, (int)y, (int)k, (int)k);
    x += k + gap;
    b.setBounds((int)x, (int)y, (int)k, (int)k);
    x += k + gap;
    c.setBounds((int)x, (int)y, (int)k, (int)k);
  };

  auto layout4 = [&](juce::Rectangle<float> area, juce::Component &a,
                     juce::Component &b, juce::Component &c, juce::Component &d) {
    const float k = 90.0f;
    const float gap = juce::jlimit(10.0f, 26.0f, (area.getWidth() - 36.0f - k * 4.0f) / 3.0f);
    const float totalW = k * 4.0f + gap * 3.0f;
    float x = area.getCentreX() - totalW * 0.5f;
    const float y = area.getY() + 74.0f;
    a.setBounds((int)x, (int)y, (int)k, (int)k);
    x += k + gap;
    b.setBounds((int)x, (int)y, (int)k, (int)k);
    x += k + gap;
    c.setBounds((int)x, (int)y, (int)k, (int)k);
    x += k + gap;
    d.setBounds((int)x, (int)y, (int)k, (int)k);
  };

  layout3(L.fxSlots[0], oct1Knob, oct2Knob, octMixKnob);
  layout3(L.fxSlots[1], envAtkKnob, envDecKnob, envRangeKnob);
  layout3(L.fxSlots[2], phRateKnob, phColKnob, phMixKnob);
  layout4(L.fxSlots[3], chRateKnob, chDepthKnob, chMixKnob, chCrossoverKnob);
}

void FunkyMooseAudioProcessorEditor::layoutMaster(const juce::Rectangle<float> &r) {
  const float cx = r.getCentreX();
  const float cy = r.getCentreY() - 8.0f;

  // Center hero MASTER knob
  outKnob.setBounds((int)(cx - 54.0f), (int)(cy - 54.0f), 108, 108);

  // Clean flanking knobs between the two horizontal meters
  const float s = 62.0f;
  const float sy = cy - s * 0.5f;
  mixKnob.setBounds((int)(cx - 146.0f), (int)sy, (int)s, (int)s);
  diPhaseToggle.setBounds((int)(mixKnob.getBounds().getCentreX() - 53),
                         (int)r.getY() + 8, 106, 28);
  monoMakerKnob.setBounds((int)(cx - 244.0f), (int)sy, (int)s, (int)s);
  monoMakerToggle.setBounds((int)(cx - 294.0f), (int)(cy - 12.0f), 44, 40);
  thicknessKnob.setBounds((int)(cx - 366.0f), (int)sy, (int)s, (int)s);

  mojoLoKnob.setBounds((int)(cx + 114.0f), (int)sy, (int)s, (int)s);
  mojoHiKnob.setBounds((int)(cx + 238.0f), (int)sy, (int)s, (int)s);
}

void FunkyMooseAudioProcessorEditor::layoutElchArea(const juce::Rectangle<float> &r) {
  elch.setBounds(r.toNearestInt());
}

void FunkyMooseAudioProcessorEditor::openIrChooser() {
  auto startDir =
      lastIrDirectory.exists()
          ? lastIrDirectory
          : juce::File::getSpecialLocation(juce::File::userHomeDirectory);

  irChooser = std::make_unique<juce::FileChooser>(
      "Select a Custom IR (WAV/AIF)", startDir, "*.wav;*.aiff;*.aif");

  auto folderChooserFlags = juce::FileBrowserComponent::openMode |
                            juce::FileBrowserComponent::canSelectFiles;

  irChooser->launchAsync(
      folderChooserFlags, [safe=juce::Component::SafePointer<FunkyMooseAudioProcessorEditor>(this)](const juce::FileChooser &fc) {
        if(!safe)return;
        auto file=fc.getResult();
        if(file.existsAsFile()) {
          safe->lastIrDirectory=file.getParentDirectory();
          safe->processor.requestCustomIR(file.getFullPathName(),true);
        }
      });
}

void FunkyMooseAudioProcessorEditor::timerCallback() {
  const float oldTube=tubeSatVisual,oldGate=smartGateVisual;
  const juce::String soundText=processor.isRefinedSound()?"SOUND: REFINED":"SOUND: ORIGINAL";
  if(soundButton.getButtonText()!=soundText)soundButton.setButtonText(soundText);
  diPhaseToggle.setEnabled(processor.isRefinedSound());
  diPhaseToggle.setButtonText(diPhaseToggle.getToggleState() ? "PHASE ON" : "PHASE OFF");
  const auto modeName = processor.getRequestedLiveMode() ? "LIVE" : "STUDIO";
  const juce::String modeText = processor.isModeChangePending()
      ? juce::String(modeName) + " (pending)"
      : juce::String(modeName) + (processor.getProcessingLatencyMs() > 0.0f
          ? " " + juce::String(processor.getProcessingLatencyMs(), 2) + " ms" : "");
  if (processingModeButton.getButtonText() != modeText)
    processingModeButton.setButtonText(modeText);

  
  // Update Preset Name Sync
  if (processor.currentPresetName.isNotEmpty() && presetSelector.getButtonText() != processor.currentPresetName) {
      presetSelector.setButtonText(processor.currentPresetName);
  }

  // MIDI Learn UI Sync
  bool isLearnActive = processor.isMidiLearnActive.load();
  bool isWaiting = processor.learningParamIndex.load() >= 0;

  auto currentText = midiLearnBtn.getButtonText();

  if (!isLearnActive && isWaiting && currentText != "WAITING...") {
    midiLearnBtn.setButtonText("WAITING...");
  } else if (!isLearnActive && !isWaiting && currentText != "MIDI LRN") {
    midiLearnBtn.setButtonText("MIDI LRN");
  }

  // Update Compressor GR Meter
  compGr.setLevel(juce::Decibels::decibelsToGain(
      processor.getCompGainReductionDb()));

  // Sync Tube Sat Indicator (Instant rise, slow fall)
  float peak = processor.getSaturationLevel();
  if (peak > tubeSatVisual)
    tubeSatVisual = peak;
  else
    tubeSatVisual *= 0.92f; // Slower decay for better visibility

  // Sync Smart Gate Activity
  float gateAct = processor.getGateActivity();
  if (gateAct > smartGateVisual)
    smartGateVisual = gateAct;
  else
    smartGateVisual *= 0.85f;

  refreshSkin();

  // Reflect host automation / restored sessions without sending another gesture.
  if (auto* raw = processor.apvts.getRawParameterValue("cabType")) {
    const auto selected = juce::roundToInt(raw->load());
    for (size_t i = 0; i < cabChoices.size(); ++i)
      cabChoices[i].setToggleState(selected == (int)i, juce::dontSendNotification);
    const auto status = processor.getIRStatus();
    loadIRButton.setButtonText(status == IRLoader::Status::loading ? "LOADING..." : "LOAD IR");
    loadIRButton.setTooltip(status == IRLoader::Status::error ? processor.getIRError()
        : "Load a custom cabinet impulse response (WAV / AIFF)");
  }

  // --- Visual Dimming for all modules ---
  {
    auto setAlphaForModule = [](bool isOn,
                                std::initializer_list<juce::Component *> comps) {
      const float targetAlpha = isOn ? 1.0f : 0.76f;
      for (auto *c : comps) {
        if (std::abs(c->getAlpha() - targetAlpha) > 0.01f)
          c->setAlpha(targetAlpha);
      }
    };

    // Amp
    setAlphaForModule(ampOnToggle.getToggleState(),
                      {&gainKnob, &bassKnob, &midKnob, &trebleKnob, &volumeKnob,
                       &slapToggle, &tubeToggle, &lowCutToggle,
                       &ampAutoGainToggle});

    // Comp
    setAlphaForModule(compOn.getToggleState(),
                      {&compInKnob, &compThreshKnob, &compMakeKnob,
                       &compAtkKnob, &compRelKnob, &compMixKnob, &ratioBox,
                       &compAutoMakeupToggle, &punchButton});

    // FX Slot 0 (Octaver)
    setAlphaForModule(octOn.getToggleState(),
                      {&oct1Knob, &oct2Knob, &octMixKnob});

    // FX Slot 1 (Envelope)
    setAlphaForModule(envOn.getToggleState(),
                      {&envAtkKnob, &envDecKnob, &envRangeKnob});

    // FX Slot 2 (Phaser)
    setAlphaForModule(phaserOn.getToggleState(),
                      {&phRateKnob, &phColKnob, &phMixKnob});

    // FX Slot 3 (Chorus)
    setAlphaForModule(chorusOn.getToggleState(),
                      {&chRateKnob, &chDepthKnob, &chMixKnob,
                       &chCrossoverKnob});

    // Master
    setAlphaForModule(masterOn.getToggleState(),
                      {&outKnob, &mixKnob, &monoMakerKnob, &monoMakerToggle,
                       &autoGainToggle});
  }

  // Input RMS
  const float inRms = processor.getInRms();
  {
    const float inDb = juce::Decibels::gainToDecibels(inRms, -80.0f);
    const float inVu01 =
        juce::jmap(juce::jlimit(-60.0f, 0.0f, inDb), -60.0f, 0.0f, 0.0f, 1.0f);
    inVu.setLevel(inVu01);
  }

  // Output RMS
  const float outRms = processor.getOutRms();
  {
    const float outDb = juce::Decibels::gainToDecibels(outRms, -80.0f);
    const float outVu01 =
        juce::jmap(juce::jlimit(-60.0f, 0.0f, outDb), -60.0f, 0.0f, 0.0f, 1.0f);
    outVu.setLevel(outVu01);
  }

  // Elch: one unified call (internal smoothing, no flicker)
  const float grDb = processor.getCompGainReductionDb();
  const bool punchOn = processor.isPunchEnabledForUI();
  elch.setMooseState(inRms, outRms, grDb, punchOn);

  // Stats Update
  // Stats Update (CPU only)
  statsHUD.update(processor.getCPUUsage());

  // MIDI Activity Indicator update (polled from processor)
  float pMidi = processor.getMidiActivity();
  if (pMidi > 0.001f) {
    midiActivityIndicatorLevel = 1.0f;  // Reset peak
    processor.midiActivity.store(0.0f); // Consume the event
  } else {
    midiActivityIndicatorLevel *= 0.88f; // Smooth decay
  }
  midiIndicator.setLevel(midiActivityIndicatorLevel);

  // Tuner Check: Ensure text is white
  tunerToggle.setColour(juce::ToggleButton::textColourId, juce::Colours::white);

  const auto layout=getLayout();
  uint64_t mask=0;int bit=0;
  for(const auto* button:{&autoGateToggle,&compOn,&octOn,&envOn,&ampOnToggle,&tubeToggle,&phaserOn,&chorusOn,&masterOn})
    mask|=uint64_t(button->getToggleState())<<bit++;
  const int cabinet=(int)processor.apvts.getRawParameterValue("cabType")->load();
  mask|=uint64_t(cabinet)<<bit;
  if(mask!=lastFlowMask){content.repaint(layout.chainBar.toNearestInt());lastFlowMask=mask;}
  if(cabinet!=lastCabCurve){content.repaint(layout.cab.toNearestInt());lastCabCurve=cabinet;}
  if(std::abs(oldTube-tubeSatVisual)>.001f)content.repaint(tubeToggle.getBounds().expanded(16));
  if(std::abs(oldGate-smartGateVisual)>.001f)content.repaint(autoGateToggle.getBounds().expanded(16));
}

void FunkyMooseAudioProcessorEditor::paint(juce::Graphics &g) {
  g.fillAll(juce::Colours::black);
}
