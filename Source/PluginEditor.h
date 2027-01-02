#pragma once

#include "JuceIncludes.h"
#include "PluginProcessor.h"

#include "Skins.h"
#include "ui/ElchComponent.h"
#include "ui/FunkyMooseLookAndFeel.h"
#include "ui/TunerComponent.h"

// CMake JUCE project: no <JuceHeader.h>. Use JuceIncludes.h.

class FunkyMooseAudioProcessorEditor : public juce::AudioProcessorEditor,
                                       private juce::Timer {
public:
  explicit FunkyMooseAudioProcessorEditor(FunkyMooseAudioProcessor &);
  ~FunkyMooseAudioProcessorEditor() override;

  void paint(juce::Graphics &) override;
  void resized() override;


private:
  struct HoverKnob : public juce::Slider {
    using juce::Slider::Slider;
  };

  struct SimpleVUMeter : public juce::Component {
    explicit SimpleVUMeter(FunkyMooseAudioProcessorEditor &o) : owner(o) {}

    void setGRMode(bool b) { isGR = b; }

    void setVertical(bool b) {
      isVertical = b;
      repaint();
    }

    void setLevel(float lin) {
      level = juce::jlimit(0.0f, 1.0f, lin);

      // Peak hold (increased for longer persistence)
      if (level >= peak) {
        peak = level;
        peakHoldFrames = 24; // Increased from 12
      } else {
        if (peakHoldFrames > 0)
          --peakHoldFrames;
        else
          peak *= 0.96f; // Slower decay
      }

      repaint();
    }

    void paint(juce::Graphics &g) override {
      auto r = getLocalBounds().toFloat();

      // 1. Deeply recessed smoked-glass housing
      juce::ColourGradient housingGrad(juce::Colour(0xff06080b), r.getX(),
                                       r.getY(), juce::Colour(0xff0f131a),
                                       r.getX(), r.getBottom(), false);
      g.setGradientFill(housingGrad);
      g.fillRoundedRectangle(r, 6.0f);

      // Top inner shadow + bottom rim catch-light
      g.setColour(juce::Colours::black.withAlpha(0.92f));
      g.drawRoundedRectangle(r.reduced(0.5f), 6.0f, 1.8f);
      g.setColour(juce::Colours::white.withAlpha(0.10f));
      g.drawLine(r.getX() + 6.0f, r.getBottom() - 0.8f, r.getRight() - 6.0f,
                 r.getBottom() - 0.8f, 1.0f);

      // 2. Precision 3D LED Segments (Green -> Amber -> Red; NO overlapping text!)
      auto inner = r.reduced(5.0f, 5.0f);
      const int numSegments = isVertical ? 20 : 40;
      const float gap = isVertical ? 2.2f : 2.0f;
      const float vuMapping =
          juce::jlimit(0.0f, 1.0f, std::pow(level, isGR ? 0.45f : 0.50f));

      auto getSegCol = [this](float pos) {
        if (isGR) {
          if (pos < 0.55f)
            return juce::Colour(0xff2dd4f5);
          if (pos < 0.82f)
            return juce::Colour(0xfff5a623);
          return juce::Colour(0xffef4444);
        }
        if (pos < 0.62f)
          return juce::Colour(0xff22c55e);
        if (pos < 0.84f)
          return juce::Colour(0xfff5a623);
        return juce::Colour(0xffef4444);
      };

      for (int i = 0; i < numSegments; ++i) {
        const float pos = (float)i / (float)(numSegments - 1);
        const juce::Colour segCol = getSegCol(pos);
        const bool active = isGR ? ((1.0f - pos) <= (1.0f - level) && level < 0.99f)
                                 : (pos <= vuMapping && level > 0.004f);

        juce::Rectangle<float> segRect;
        if (isVertical) {
          const float segH =
              (inner.getHeight() - (float)(numSegments - 1) * gap) /
              (float)numSegments;
          const float sy = inner.getY() + (float)i * (segH + gap);
          segRect = {inner.getX(), sy, inner.getWidth(), segH};
        } else {
          const float segW =
              (inner.getWidth() - (float)(numSegments - 1) * gap) /
              (float)numSegments;
          const float sx = inner.getX() + (float)i * (segW + gap);
          segRect = {sx, inner.getY(), segW, inner.getHeight()};
        }

        if (active) {
          g.setColour(segCol.withAlpha(0.24f));
          g.fillRoundedRectangle(segRect.expanded(1.2f), 2.0f);
          g.setColour(segCol.withAlpha(0.95f));
          g.fillRoundedRectangle(segRect, 1.5f);
          g.setColour(juce::Colours::white.withAlpha(0.30f));
          g.fillRoundedRectangle(segRect.withHeight(juce::jmax(1.0f, segRect.getHeight() * 0.35f)), 1.0f);
        } else {
          g.setColour(segCol.darker(0.8f).withAlpha(0.14f));
          g.fillRoundedRectangle(segRect, 1.5f);
        }
      }

      // 3. Crisp Peak Hold Indicator
      if (!isGR && peak > 0.01f) {
        const float peakVu =
            juce::jlimit(0.0f, 1.0f, std::pow(peak, 0.50f));
        const int peakIdx = juce::jlimit(
            0, numSegments - 1, (int)(peakVu * (float)(numSegments - 1)));
        const float segW =
            (inner.getWidth() - (float)(numSegments - 1) * gap) /
            (float)numSegments;
        const float sx = inner.getX() + (float)peakIdx * (segW + gap);
        const juce::Rectangle<float> pRect(sx, inner.getY(), segW,
                                           inner.getHeight());
        g.setColour(juce::Colours::white.withAlpha(0.92f));
        g.fillRoundedRectangle(pRect, 1.5f);
      }

      // 4. Subtle anti-reflective smoked glass sheen (top half)
      juce::ColourGradient glassG(
          juce::Colours::white.withAlpha(0.10f), r.getX(), r.getY(),
          juce::Colours::transparentWhite, r.getX(), r.getCentreY(), false);
      g.setGradientFill(glassG);
      g.fillRoundedRectangle(r.reduced(1.0f).withHeight(r.getHeight() * 0.48f),
                             5.0f);
    }

    float level = 0.0f;
    float peak = 0.0f;
    int peakHoldFrames = 0;
    bool isGR = false;
    bool isVertical = false;
    juce::String meterLabel;
    FunkyMooseAudioProcessorEditor &owner;
  };

  struct StatsHUD : public juce::Component {
    void paint(juce::Graphics &g) override {
      auto area = getLocalBounds().toFloat().reduced(0.5f);
      const juce::Colour dotCol =
          cpuUsage > 0.45f ? juce::Colour(0xfff5a623) : juce::Colour(0xff22c55e);

      g.setColour(juce::Colour(0xff0b0e13));
      g.fillRoundedRectangle(area, 6.0f);
      g.setColour(juce::Colour(0xff2a3242));
      g.drawRoundedRectangle(area, 6.0f, 1.0f);

      const float dotR = 3.5f;
      g.setColour(dotCol.withAlpha(0.35f));
      g.fillEllipse(area.getX() + 10.0f - dotR, area.getCentreY() - dotR - 1.0f,
                    (dotR + 1.0f) * 2.0f, (dotR + 1.0f) * 2.0f);
      g.setColour(dotCol);
      g.fillEllipse(area.getX() + 11.0f - dotR, area.getCentreY() - dotR,
                    dotR * 2.0f, dotR * 2.0f);

      g.setFont(juce::FontOptions(18.0f, juce::Font::bold));
      g.setColour(juce::Colour(0xffcfd6e4));
      const juce::String text =
          "CPU " + juce::String(cpuUsage * 100.0f, 1) + "%";
      g.drawText(text, area.withTrimmedLeft(16.0f), juce::Justification::centred);
    }

    void update(float cpu) {
      cpuUsage = cpu;
      repaint();
    }
    void setCPU(float cpu) {
      cpuUsage = cpu;
      repaint();
    }

    float cpuUsage = 0.0f;
  };

  struct ContentCanvas : public juce::Component {
    explicit ContentCanvas(FunkyMooseAudioProcessorEditor &o) : owner(o) {}
    void paint(juce::Graphics &g) override { owner.paintContent(g); }
    void resized() override { owner.layoutContent(); }
    FunkyMooseAudioProcessorEditor &owner;
  };

  void paintContent(juce::Graphics &);
  void layoutContent();
  struct LayoutRects;
  LayoutRects getLayout() const;

  void layoutAmp(const juce::Rectangle<float> &r);
  void layoutComp(const juce::Rectangle<float> &r);
  void layoutFx(const juce::Rectangle<float> &r);
  void layoutMaster(const juce::Rectangle<float> &r);
  void layoutElchArea(const juce::Rectangle<float> &r);
  juce::File getPresetsFolder();
  void loadFactoryPresets();
  void openIrChooser();

  struct MidiIndicator : public juce::Component {
    void setLevel(float v) {
      level = v;
      repaint();
    }
    void paint(juce::Graphics &g) override {
      auto area = getLocalBounds().toFloat();
      const float r = 5.5f;
      const auto led =
          juce::Rectangle<float>(r * 2.0f, r * 2.0f)
              .withCentre({area.getCentreX(), area.getCentreY()});
      g.setColour(juce::Colour(0xff0b0e13));
      g.fillEllipse(led.expanded(2.0f));
      if (level > 0.02f) {
        const juce::Colour c(0xff2dd4f5);
        g.setColour(c.withAlpha(0.32f * level));
        g.fillEllipse(led.expanded(4.0f));
        g.setColour(c.withAlpha(0.3f + 0.7f * level));
        g.fillEllipse(led);
      } else {
        g.setColour(juce::Colour(0xff26303d));
        g.fillEllipse(led);
      }
      g.setColour(juce::Colours::white.withAlpha(0.14f));
      g.drawEllipse(led.expanded(2.0f), 0.9f);
    }
    float level = 0.0f;
  };

  void timerCallback() override;
  void refreshSkin();
  int displayedBaseSkin = -1;
  int displayedGenreSkin = -2;

  // Typography helpers (crisp)
  void drawLabel(juce::Graphics &g, juce::Rectangle<float> r,
                 const juce::String &text, float size,
                 juce::Justification just = juce::Justification::centred,
                 bool isTopRow = false) const;

  static constexpr int designW = 2048;
  static constexpr int designH = 1152;

  FunkyMooseAudioProcessor &processor;
  FunkyMooseLookAndFeel lookAndFeel;

  // AMP (big knobs)
  HoverKnob gainKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                     juce::Slider::NoTextBox};
  HoverKnob bassKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                     juce::Slider::NoTextBox};
  HoverKnob midKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                    juce::Slider::NoTextBox};
  HoverKnob trebleKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                       juce::Slider::NoTextBox};
  HoverKnob volumeKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                       juce::Slider::NoTextBox};
  HoverKnob sagKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                    juce::Slider::NoTextBox};

  juce::ToggleButton slapToggle;
  juce::ToggleButton tubeToggle;
  juce::ToggleButton lowCutToggle;
  juce::ToggleButton ampOnToggle;
  juce::ToggleButton ampAutoGainToggle{"AUTO"};

  // COMP (small knobs + ratio)
  HoverKnob compInKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                       juce::Slider::NoTextBox};
  HoverKnob compThreshKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                           juce::Slider::NoTextBox};
  HoverKnob compMakeKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                         juce::Slider::NoTextBox};
  HoverKnob compAtkKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                        juce::Slider::NoTextBox};
  HoverKnob compRelKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                        juce::Slider::NoTextBox};
  HoverKnob compMixKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                        juce::Slider::NoTextBox};
  juce::ComboBox ratioBox;
  // Module on/off (UI toggles; wiring to DSP can come later)
  juce::ToggleButton compOn;
  juce::ToggleButton punchButton{"PUNCH"};
  juce::ToggleButton compAutoMakeupToggle{"AUTO"};
  juce::ToggleButton octOn, envOn, phaserOn, chorusOn,
      fxParallelToggle{"PARALLEL"}; // New

  juce::ToggleButton masterOn;

  // Preset & Skin UI
  juce::TextButton presetSelector{"Default"};
  juce::TextButton savePresetButton{"SAVE"};
  juce::TextButton openFolderButton{"FOLD"};
  juce::TextButton midiLearnBtn{"MIDI LRN"};   // New
  juce::ToggleButton toggleTooltips{"Values"}; // New Toggle
  StatsHUD statsHUD;                           // New Custom HUD

  // Big meter (top)
  SimpleVUMeter inVu;
  SimpleVUMeter compGr;
  juce::ToggleButton autoGateToggle{"AUTO GATE"};

  // Bottom right: output VU + Elch
  SimpleVUMeter outVu;
  ElchComponent elch;

  // FX (small knobs)
  HoverKnob oct1Knob{juce::Slider::RotaryHorizontalVerticalDrag,
                     juce::Slider::NoTextBox};
  HoverKnob oct2Knob{juce::Slider::RotaryHorizontalVerticalDrag,
                     juce::Slider::NoTextBox};
  HoverKnob octMixKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                       juce::Slider::NoTextBox};

  HoverKnob envAtkKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                       juce::Slider::NoTextBox};
  HoverKnob envDecKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                       juce::Slider::NoTextBox};
  HoverKnob envRangeKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                         juce::Slider::NoTextBox};

  HoverKnob phRateKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                       juce::Slider::NoTextBox};
  HoverKnob phColKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                      juce::Slider::NoTextBox};
  HoverKnob phMixKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                      juce::Slider::NoTextBox};

  HoverKnob chRateKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                       juce::Slider::NoTextBox};
  HoverKnob chDepthKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                        juce::Slider::NoTextBox};
  HoverKnob chMixKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                      juce::Slider::NoTextBox};
  HoverKnob chCrossoverKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                            juce::Slider::NoTextBox};

  // MASTER
  HoverKnob outKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                    juce::Slider::NoTextBox};
  HoverKnob mixKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                    juce::Slider::NoTextBox};
  HoverKnob monoMakerKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                          juce::Slider::NoTextBox}; // New
  HoverKnob irMixKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                      juce::Slider::NoTextBox}; // New
  HoverKnob thicknessKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                          juce::Slider::NoTextBox}; // NewSaturation

  // Mojo Advanced
  HoverKnob mojoLoKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                       juce::Slider::NoTextBox};
  HoverKnob mojoHiKnob{juce::Slider::RotaryHorizontalVerticalDrag,
                       juce::Slider::NoTextBox};

  juce::ToggleButton autoGainToggle{"AUTO"};    // New
  juce::ToggleButton diPhaseToggle{"PHASE"};
  juce::ToggleButton monoMakerToggle;
  juce::TextButton skinButton{"Skins"};
  juce::TextButton processingModeButton{"LIVE"};
  juce::TextButton soundButton{"SOUND: REFINED"};
  uint64_t lastFlowMask=~uint64_t{0};
  int lastCabCurve=-1;
  std::array<juce::TextButton, 4> cabChoices;
  juce::TextButton loadIRButton{"LOAD IR"};

  juce::ToggleButton tunerToggle, monoInputButton;
  std::unique_ptr<TunerComponent> tunerOverlay;

  ContentCanvas content{*this};

  std::unique_ptr<juce::FileChooser> irChooser;
  juce::File lastIrDirectory;

  // Attachments
  using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
  using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
  using ComboAttachment =
      juce::AudioProcessorValueTreeState::ComboBoxAttachment;

  std::unique_ptr<SliderAttachment> gainAtt, bassAtt, midAtt, trebleAtt, volAtt;
  std::unique_ptr<ButtonAttachment> slapAtt, ampOnAtt, tubeAtt, lowCutAtt;

  std::unique_ptr<ButtonAttachment> compOnAtt;
  std::unique_ptr<ButtonAttachment> punchAtt;
  std::unique_ptr<SliderAttachment> compInAtt, compThrAtt, compMkAtt,
      compAtkAtt, compRelAtt, compMixAtt;
  std::unique_ptr<ComboAttachment> compRatAtt;

  std::unique_ptr<ButtonAttachment> octOnAtt;
  std::unique_ptr<SliderAttachment> oct1Att, oct2Att, octMixAtt;

  std::unique_ptr<ButtonAttachment> envOnAtt;
  std::unique_ptr<SliderAttachment> envAtkAtt, envDecAtt, envRngAtt;

  std::unique_ptr<ButtonAttachment> phOnAtt;
  std::unique_ptr<SliderAttachment> phRateAtt, phColAtt, phMixAtt;

  std::unique_ptr<ButtonAttachment> chOnAtt, fxParallelAtt; // Added Parallel
  std::unique_ptr<SliderAttachment> chRateAtt, chDepthAtt, chMixAtt,
      chCrossoverAtt;

  std::unique_ptr<SliderAttachment>      outAtt,
      mixAtt,
      monoMakerAtt,
      irMixAtt,
      mojoLoAttach,
      mojoHiAttach,
      ampSagAtt,
      thicknessAtt;
  std::unique_ptr<ButtonAttachment> autoGainAtt, monoMakerOnAtt, masterOnAtt,
      autoGateAtt;
  std::unique_ptr<ButtonAttachment> diPhaseAtt;
  std::unique_ptr<ButtonAttachment> skinAttachment;
  std::unique_ptr<ButtonAttachment> ampAutoGainAtt, compAutoMakeupAtt,
      tunerAttachment, monoInputAtt;

  // Visuals
  Skins::Palette currentPalette;
  Skins::Palette targetPalette;
  float transitionProgress = 1.0f; // 1.0 = no transition active
  float tubeSatVisual = 0.0f;
  float smartGateVisual = 0.0f;
  float cpuUsage = 0.0f;
  int latencySamples = 0;

  // Cached/pre-rendered textures to reduce paint overhead
  juce::Image cachedPlateTexture;
  juce::Image cachedSkinOverlay;
  int cachedSkinIndex = -1;

  // Cached Background for ContentCanvas (Static Layout)
  juce::Image cachedContentBackground;
  void updateStaticBackground();

  // Glow Cache (Pre-rendered soft shapes)
  juce::Image cachedFxGlow;
  juce::Image cachedMasterGlow;
  void updateGlowCaches();

  // Ensure heavy-to-render textures are prepared (lazy)
  void ensureCachedTextures(int skinIndex);

  juce::ImageComponent overlayComp;
  MidiIndicator midiIndicator;
  float midiActivityIndicatorLevel = 0.0f;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FunkyMooseAudioProcessorEditor)
};
