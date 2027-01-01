#pragma once
#include "../JuceIncludes.h"

namespace HardwareSurface {
// Used only while rebuilding the editor's static background, never per frame.
inline void brushedMetal(juce::Graphics& g, juce::Rectangle<float> r,
                         juce::Colour top, juce::Colour bottom, int seed) {
  juce::Graphics::ScopedSaveState save(g);
  juce::Path clip;
  clip.addRoundedRectangle(r, 10.0f);
  g.reduceClipRegion(clip);
  juce::ColourGradient finish(top, r.getX(), r.getY(), bottom, r.getX(), r.getBottom(), false);
  finish.addColour(0.25, top.darker(0.16f));
  finish.addColour(0.55, bottom.brighter(0.055f));
  g.setGradientFill(finish);
  g.fillRect(r);
  juce::Random random(seed);
  for (int i = 0; i < (int)(r.getWidth() * r.getHeight() / 100.0f); ++i) {
    const auto x = r.getX() + random.nextFloat() * r.getWidth();
    const auto y = r.getY() + random.nextFloat() * r.getHeight();
    const auto length = 8.0f + random.nextFloat() * 110.0f;
    g.setColour((i % 3 == 0 ? juce::Colours::white : juce::Colours::black)
                    .withAlpha(0.018f + random.nextFloat() * 0.045f));
    g.drawLine(x, y, x + length, y, 0.65f);
  }
}

inline void screw(juce::Graphics& g, float x, float y) {
  g.setColour(juce::Colours::black.withAlpha(0.9f));
  g.fillEllipse(x - 9, y - 7, 18, 18);
  g.setGradientFill(juce::ColourGradient(juce::Colour(0xff9a9688), x - 5, y - 6,
                                        juce::Colour(0xff232423), x + 5, y + 6, false));
  g.fillEllipse(x - 7, y - 7, 14, 14);
  g.setColour(juce::Colour(0xff090b0b));
  g.drawEllipse(x - 5, y - 5, 10, 10, 1.3f);
  g.drawLine(x - 3, y + 2, x + 3, y - 2, 2.0f);
  g.setColour(juce::Colours::white.withAlpha(0.24f));
  g.drawLine(x - 3, y + 3, x + 3, y - 1, 0.7f);
}
}
