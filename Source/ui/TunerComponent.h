#pragma once
#include "../JuceIncludes.h"
#include "../dsp/AudioFifo.h"
#include "../dsp/TunerMath.h"
#include "../engine/TunerAnalyzer.h"

class TunerComponent : public juce::Component, private juce::Timer {
public:
  explicit TunerComponent(const TunerAnalyzer& source):analyzer(source){setOpaque(false);}
  void prepare(double){startTimerHz(25);}

  ~TunerComponent() override { stopTimer(); }

  void paint(juce::Graphics &g) override {
    auto r = getLocalBounds().toFloat();

    g.setColour(juce::Colour(0xff151515));
    g.fillRoundedRectangle(r, 4.0f);

    g.setColour(juce::Colours::black.withAlpha(0.6f));
    g.drawRoundedRectangle(r, 4.0f, 1.5f);

    juce::ColourGradient glassG(juce::Colours::white.withAlpha(0.05f), r.getX(),
                                r.getY(), juce::Colours::transparentWhite,
                                r.getX(), r.getBottom(), false);
    g.setGradientFill(glassG);
    g.fillRoundedRectangle(r, 4.0f);

    if (!note.valid) {
      g.setColour(juce::Colour(0xffff4400).withAlpha(0.2f)); // Dimmed Nixie Red
      g.setFont(juce::FontOptions(32.0f, juce::Font::bold));
      g.drawFittedText("- - -", getLocalBounds(), juce::Justification::centred,
                       1);
      return;
    }

    auto noteArea = r.removeFromLeft(60.0f);
    // Warm Nixie Glow for Note
    juce::Colour nixieOrange = juce::Colour(0xffff6600);
    g.setColour(nixieOrange);
    g.setFont(juce::FontOptions(32.0f, juce::Font::bold)); // Slightly larger

    // Outer Bloom for note
    for (int i = 1; i <= 3; ++i) {
      g.setColour(nixieOrange.withAlpha(0.15f / (float)i));
      g.drawText(note.name,
                 noteArea.withHeight(r.getHeight()).expanded((float)i),
                 juce::Justification::centred);
    }
    g.setColour(juce::Colour(0xffffccaa)); // Hot neon core
    g.drawText(note.name, noteArea.withHeight(r.getHeight()),
               juce::Justification::centred);

    g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
    g.setColour(nixieOrange.withAlpha(0.8f));
    g.drawText(juce::String(note.octave),
               noteArea.withBottom(r.getBottom() - 4.0f),
               juce::Justification::centredBottom);

    auto meterArea = r.reduced(10.0f, 6.0f);

    g.setColour(nixieOrange.withAlpha(0.15f));
    const int numTicks = 21;
    for (int i = 0; i < numTicks; ++i) {
      float x = meterArea.getX() +
                (float)i * (meterArea.getWidth() / (float)(numTicks - 1));
      float h = (i == 0 || i == 10 || i == 20) ? 8.0f : 4.0f;
      g.drawLine(x, meterArea.getCentreY() - h, x, meterArea.getCentreY() + h,
                 1.0f);
    }

    float centerX = meterArea.getCentreX();
    float centerY = meterArea.getCentreY();
    bool inTune = std::abs(note.cents) <= 3;

    if (inTune) {
      juce::Colour limeNixie = juce::Colour(0xff44ff00);
      g.setColour(limeNixie.withAlpha(0.3f));
      g.fillEllipse(centerX - 16, centerY - 16, 32, 32);
      g.setColour(limeNixie);
      g.fillEllipse(centerX - 10, centerY - 10, 20, 20);
      g.setColour(juce::Colours::white.withAlpha(0.8f));
      g.fillEllipse(centerX - 6, centerY - 8, 8, 8);
    }

    float needleX = juce::jmap((float)note.cents, -50.0f, 50.0f,
                               meterArea.getX(), meterArea.getRight());
    // Needle as an intense glowing filament
    juce::Colour needleCol = juce::Colour(0xffffaa00);
    if (std::abs(note.cents) > 3) {
      float factor = std::abs((float)note.cents) / 50.0f;
      needleCol = needleCol.interpolatedWith(juce::Colour(0xffff2200), factor);
    }

    // Bloom for needle
    for (int i = 1; i <= 4; i++) {
      g.setColour(needleCol.withAlpha(0.2f / (float)i));
      g.drawLine(needleX, meterArea.getY(), needleX, meterArea.getBottom(),
                 3.0f + i * 2.0f);
    }
    g.setColour(juce::Colour(0xffffffff)); // Hot core
    g.drawLine(needleX, meterArea.getY(), needleX, meterArea.getBottom(), 2.0f);

    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    g.setColour(needleCol.withAlpha(0.9f));
    g.drawText(juce::String(note.cents) + " CT",
               meterArea.removeFromTop(12).withWidth(meterArea.getWidth()),
               juce::Justification::right);
  }

private:
  void timerCallback() override {
    const float frequency=analyzer.getFrequency();
    if(frequency>0) {
      smoothedFreq=smoothedFreq<=0?frequency:.7f*smoothedFreq+.3f*frequency;
      note=freqToNote(smoothedFreq);
    }else{note={};smoothedFreq=0;}
    repaint();
  }

  const TunerAnalyzer& analyzer;
  TunerNote note;
  float smoothedFreq=0;
};
