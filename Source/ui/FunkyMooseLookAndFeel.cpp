#include "FunkyMooseLookAndFeel.h"

namespace {
const juce::Colour kBodyTop(0xff475062);
const juce::Colour kBodyBottom(0xff12161d);
const juce::Colour kWellDark(0xff0b0e13);
} // namespace

FunkyMooseLookAndFeel::FunkyMooseLookAndFeel() {
  setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff141820));
  setColour(juce::PopupMenu::textColourId, juce::Colour(0xffeef1f6));
  setColour(juce::PopupMenu::headerTextColourId, juce::Colour(0xff8b95a8));
  setColour(juce::PopupMenu::highlightedBackgroundColourId,
            accentColor.withAlpha(0.22f));
  setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
}

void FunkyMooseLookAndFeel::drawRotarySlider(
    juce::Graphics &g, int x, int y, int width, int height, float sliderPos,
    float rotaryStartAngle, float rotaryEndAngle, juce::Slider &slider) {
  juce::ignoreUnused(rotaryStartAngle, rotaryEndAngle);

  const juce::String id = slider.getComponentID().trim();
  const juce::String name = slider.getName();
  const bool isMaster = id.equalsIgnoreCase("MASTER") && name == "MASTER_OUT";

  // Dynamic skin-driven primary/secondary accent duo
  const bool useSecondary =
      id.equalsIgnoreCase("AMP") || id.equalsIgnoreCase("OCT") ||
      id.equalsIgnoreCase("PH") || isMaster;
  const juce::Colour ledCol =
      useSecondary ? secondaryAccentColor : accentColor;

  const juce::Rectangle<float> fullBounds(
      (float)x, (float)y, (float)width, (float)height);
  const float minDim = juce::jmin(fullBounds.getWidth(), fullBounds.getHeight());
  const float cx = fullBounds.getCentreX();
  const float cy = fullBounds.getCentreY();
  const float outerR = minDim * 0.5f - 4.0f;
  const float arcR = outerR - 3.0f;
  const float bodyR = outerR - (isMaster ? 10.0f : 8.0f);

  const float startAngle = juce::MathConstants<float>::pi * 0.75f;
  const float endAngle = juce::MathConstants<float>::pi * 2.25f;
  const float angle = startAngle + juce::jlimit(0.0f, 1.0f, sliderPos) *
                                       (endAngle - startAngle);

  // 0. Crisp radial tick marks around knob for instant readability
  {
    constexpr int numTicks = 11;
    const float tIn = outerR + 0.5f;
    const float tOut = outerR + 3.2f;
    for (int i = 0; i < numTicks; ++i) {
      const float frac = (float)i / (float)(numTicks - 1);
      const float a = startAngle + frac * (endAngle - startAngle);
      const bool lit = frac <= sliderPos + 0.01f;
      g.setColour(lit ? ledCol.withAlpha(0.75f)
                      : juce::Colours::white.withAlpha(i % 5 == 0 ? 0.28f : 0.14f));
      g.drawLine(cx + std::sin(a) * tIn, cy - std::cos(a) * tIn,
                 cx + std::sin(a) * tOut, cy - std::cos(a) * tOut,
                 (i % 5 == 0) ? 1.4f : 1.0f);
    }
  }

  // 1. Recessed milled well + subtle outer collar
  {
    const auto wellRect =
        juce::Rectangle<float>(outerR * 2.0f + 2.0f, outerR * 2.0f + 2.0f)
            .withCentre({cx, cy});
    g.setColour(kWellDark.withAlpha(0.75f));
    g.fillEllipse(wellRect);
    g.setColour(juce::Colours::white.withAlpha(0.08f));
    g.drawEllipse(wellRect, 0.9f);
  }

  // 2. Sunken 270-degree LED arc track
  const float trackThick = isMaster ? 4.4f : 3.4f;
  {
    juce::Path trackPath;
    trackPath.addCentredArc(cx, cy, arcR, arcR, 0.0f, startAngle, endAngle,
                            true);
    g.setColour(juce::Colour(0xff1d232e));
    g.strokePath(trackPath,
                 juce::PathStrokeType(trackThick + 1.0f,
                                      juce::PathStrokeType::curved,
                                      juce::PathStrokeType::rounded));
  }

  // 3. Active glowing LED halo arc (Cyan or Amber)
  if (sliderPos > 0.004f) {
    juce::Path activePath;
    activePath.addCentredArc(cx, cy, arcR, arcR, 0.0f, startAngle, angle, true);

    // Outer ambient bloom
    g.setColour(ledCol.withAlpha(0.18f));
    g.strokePath(activePath,
                 juce::PathStrokeType(trackThick + 6.5f,
                                      juce::PathStrokeType::curved,
                                      juce::PathStrokeType::rounded));
    g.setColour(ledCol.withAlpha(0.32f));
    g.strokePath(activePath,
                 juce::PathStrokeType(trackThick + 3.0f,
                                      juce::PathStrokeType::curved,
                                      juce::PathStrokeType::rounded));
    // Crisp LED core
    g.setColour(ledCol.brighter(0.15f));
    g.strokePath(activePath,
                 juce::PathStrokeType(trackThick,
                                      juce::PathStrokeType::curved,
                                      juce::PathStrokeType::rounded));
  }

  // 4. Multi-stage cast 3D drop shadows (top-left studio key light)
  const auto bodyRect =
      juce::Rectangle<float>(bodyR * 2.0f, bodyR * 2.0f).withCentre({cx, cy});
  {
    juce::Path shadowPath;
    shadowPath.addEllipse(bodyRect);

    juce::DropShadow ambient(juce::Colours::black.withAlpha(0.65f), 14, {2, 5});
    ambient.drawForPath(g, shadowPath);

    juce::DropShadow tight(juce::Colours::black.withAlpha(0.88f), 5, {1, 2});
    tight.drawForPath(g, shadowPath);
  }

  // 5. Machined knurled metal skirt
  const int knurlCount = isMaster ? 44 : 30;
  const float skirtR = bodyR + 1.2f;
  {
    g.setColour(juce::Colour(0xff0b0e13));
    g.fillEllipse(juce::Rectangle<float>(skirtR * 2.0f, skirtR * 2.0f)
                      .withCentre({cx, cy + 1.2f}));

    for (int i = 0; i < knurlCount; ++i) {
      const float a =
          juce::MathConstants<float>::twoPi * (float)i / (float)knurlCount;
      const float light = 0.5f + 0.5f * std::cos(a + 2.35f);
      g.setColour(juce::Colours::white.withAlpha(0.04f + 0.14f * light));
      const float r1 = bodyR - 0.6f;
      const float r2 = skirtR + 0.6f;
      g.drawLine(cx + std::cos(a) * r1, cy + std::sin(a) * r1,
                 cx + std::cos(a) * r2, cy + std::sin(a) * r2, 1.1f);
    }
  }

  // 6. Sculpted anodized aluminum body cap
  {
    juce::ColourGradient capGrad(kBodyTop, cx - bodyR * 0.55f,
                                 cy - bodyR * 0.6f, kBodyBottom,
                                 cx + bodyR * 0.65f, cy + bodyR * 0.7f, false);
    g.setGradientFill(capGrad);
    g.fillEllipse(bodyRect);

    // Subtle concentric brushed rings
    const float capR = bodyR - 3.5f;
    for (float rr = capR; rr > 4.0f; rr -= 3.2f) {
      g.setColour(juce::Colours::white.withAlpha(0.025f));
      g.drawEllipse(
          juce::Rectangle<float>(rr * 2.0f, rr * 2.0f).withCentre({cx, cy}),
          0.7f);
    }

    // Specular top-left bevel highlight
    juce::ColourGradient rimHigh(juce::Colours::white.withAlpha(0.36f),
                                 cx - bodyR * 0.7f, cy - bodyR * 0.7f,
                                 juce::Colours::transparentWhite, cx, cy, true);
    g.setGradientFill(rimHigh);
    g.drawEllipse(bodyRect.reduced(0.6f), 1.6f);

    // Bottom-right dark bevel
    juce::ColourGradient rimDark(juce::Colours::transparentBlack, cx, cy,
                                 juce::Colours::black.withAlpha(0.85f),
                                 cx + bodyR * 0.75f, cy + bodyR * 0.75f, true);
    g.setGradientFill(rimDark);
    g.drawEllipse(bodyRect.reduced(0.6f), 1.6f);

    // Subtle top-face specular dome
    const float domeR = bodyR * 0.55f;
    juce::ColourGradient dome(juce::Colours::white.withAlpha(0.09f),
                              cx - bodyR * 0.22f, cy - bodyR * 0.28f,
                              juce::Colours::transparentWhite,
                              cx + domeR, cy + domeR, true);
    g.setGradientFill(dome);
    g.fillEllipse(
        juce::Rectangle<float>(domeR * 2.0f, domeR * 2.0f)
            .withCentre({cx - bodyR * 0.12f, cy - bodyR * 0.14f}));

    // Recessed inner ring groove
    g.setColour(juce::Colours::black.withAlpha(0.45f));
    g.drawEllipse(bodyRect.reduced(3.6f), 1.0f);
  }

  // 7. Crisp high-contrast pointer needle (with subtle glow tip)
  {
    const float innerDist = bodyR * 0.24f;
    const float outerDist = bodyR * 0.84f;
    const float ptrW = isMaster ? 3.2f : 2.4f;

    const juce::Point<float> p1(cx + std::sin(angle) * innerDist,
                                cy - std::cos(angle) * innerDist);
    const juce::Point<float> p2(cx + std::sin(angle) * outerDist,
                                cy - std::cos(angle) * outerDist);

    // Pointer shadow
    g.setColour(juce::Colours::black.withAlpha(0.8f));
    g.drawLine(p1.x + 1.0f, p1.y + 1.5f, p2.x + 1.0f, p2.y + 1.5f, ptrW + 0.8f);

    // Subtle LED tint glow
    g.setColour(ledCol.withAlpha(0.38f));
    g.drawLine(p1.x, p1.y, p2.x, p2.y, ptrW + 2.4f);

    // White pointer core
    g.setColour(juce::Colours::white.withAlpha(0.96f));
    g.drawLine(p1.x, p1.y, p2.x, p2.y, ptrW);
  }
}

void FunkyMooseLookAndFeel::drawToggleButton(
    juce::Graphics &g, juce::ToggleButton &button,
    bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) {
  const bool on = button.getToggleState();
  const bool hover =
      button.isMouseOverOrDragging() || shouldDrawButtonAsHighlighted;
  const bool down = button.isMouseButtonDown() || shouldDrawButtonAsDown;

  const auto buttonName = button.getName();
  const bool isMainToggle = (buttonName == "mainToggle");
  const bool isMono = (buttonName == "monoInput");
  const bool isValues = (buttonName == "tooltipToggle");
  const bool isTuner = (buttonName == "tunerToggle");
  const bool isAmber =
      (buttonName == "punchButton") || buttonName.containsIgnoreCase("auto");

  float targetW = isMainToggle ? 46.0f : 62.0f;
  float targetH = 26.0f;
  if (isMono || isValues) {
    targetW = 86.0f;
    targetH = 30.0f;
  } else if (isTuner) {
    targetW = 112.0f;
    targetH = 32.0f;
  } else if (buttonName == "punchButton") {
    targetW = 86.0f;
    targetH = 28.0f;
  }

  auto r =
      button.getLocalBounds().toFloat().withSizeKeepingCentre(targetW, targetH);
  const float rad = 6.0f;
  const juce::Colour accentCol = isAmber ? secondaryAccentColor : accentColor;

  // Raised 3D cast shadow
  if (!down) {
    juce::Path p;
    p.addRoundedRectangle(r, rad);
    juce::DropShadow ds(juce::Colours::black.withAlpha(0.68f), 6, {0, 2});
    ds.drawForPath(g, p);
  }

  // Active outer ambient glow
  if (on) {
    g.setColour(accentCol.withAlpha(0.14f));
    g.fillRoundedRectangle(r.expanded(3.0f), rad + 2.5f);
  }

  // Raised chamfered button body
  juce::ColourGradient bodyGrad =
      on ? juce::ColourGradient(accentCol.withAlpha(0.28f), r.getX(), r.getY(),
                                juce::Colour(0xff141922), r.getX(),
                                r.getBottom(), false)
         : juce::ColourGradient(juce::Colour(0xff29303e), r.getX(), r.getY(),
                                juce::Colour(0xff161b24), r.getX(),
                                r.getBottom(), false);
  g.setGradientFill(bodyGrad);
  g.fillRoundedRectangle(r, rad);

  // Specular top bevel / dark bottom border
  g.setColour(on ? accentCol.withAlpha(0.85f)
                 : (hover ? accentCol.withAlpha(0.55f)
                          : juce::Colour(0xff090c10)));
  g.drawRoundedRectangle(r.reduced(0.5f), rad, 1.2f);
  g.setColour(juce::Colours::white.withAlpha(on ? 0.24f : 0.12f));
  g.drawLine(r.getX() + 5.0f, r.getY() + 1.0f, r.getRight() - 5.0f,
             r.getY() + 1.0f, 1.0f);

  const juce::String text = button.getButtonText();
  if (isMainToggle) {
    // Sleek glowing jewel LED dot inside power toggle
    const float ledR = 6.0f;
    const auto ledRect =
        juce::Rectangle<float>(ledR * 2.0f, ledR * 2.0f)
            .withCentre(r.getCentre());

    if (on) {
      g.setColour(accentCol.withAlpha(0.28f));
      g.fillEllipse(ledRect.expanded(4.0f));
      juce::ColourGradient jewel(juce::Colours::white, ledRect.getX() + 3.0f,
                                 ledRect.getY() + 3.0f, accentCol.darker(0.3f),
                                 ledRect.getRight(), ledRect.getBottom(), true);
      g.setGradientFill(jewel);
    } else {
      g.setColour(juce::Colour(0xff2b3240));
    }
    g.fillEllipse(ledRect);
    g.setColour(juce::Colours::black.withAlpha(0.75f));
    g.drawEllipse(ledRect, 1.0f);
    return;
  }

  // Jewel LED dot + label or centered text
  if (text.isNotEmpty()) {
    g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    g.setColour(on ? accentCol.brighter(0.45f)
                   : juce::Colour(0xffb4bccb).withAlpha(hover ? 1.0f : 0.85f));
    g.drawFittedText(text, r.toNearestInt(), juce::Justification::centred, 1);
  } else {
    // Tiny pill LED (Low Cut / Tube / Slap / Gate / Parallel / Auto)
    const float ledR = 5.0f;
    const auto ledRect =
        juce::Rectangle<float>(ledR * 2.0f, ledR * 2.0f)
            .withCentre({r.getCentreX(), r.getCentreY()});
    if (on) {
      g.setColour(accentCol.withAlpha(0.30f));
      g.fillEllipse(ledRect.expanded(4.0f));
      juce::ColourGradient jewel(juce::Colours::white, ledRect.getX() + 2.5f,
                                 ledRect.getY() + 2.5f, accentCol.darker(0.2f),
                                 ledRect.getRight(), ledRect.getBottom(), true);
      g.setGradientFill(jewel);
    } else {
      g.setColour(juce::Colour(0xff262c38));
    }
    g.fillEllipse(ledRect);
    g.setColour(juce::Colours::black.withAlpha(0.7f));
    g.drawEllipse(ledRect, 1.0f);
  }
}

void FunkyMooseLookAndFeel::drawButtonBackground(
    juce::Graphics &g, juce::Button &button,
    const juce::Colour &backgroundColour, bool shouldDrawButtonAsHighlighted,
    bool shouldDrawButtonAsDown) {
  juce::ignoreUnused(backgroundColour);
  auto area = button.getLocalBounds().toFloat().reduced(0.5f);
  const bool hover = shouldDrawButtonAsHighlighted;
  const bool down = shouldDrawButtonAsDown;
  const float rad = 6.0f;

  juce::ColourGradient grad(
      down ? juce::Colour(0xff141820)
           : (hover ? juce::Colour(0xff2d3545) : juce::Colour(0xff232936)),
      area.getX(), area.getY(),
      down ? juce::Colour(0xff0d1016) : juce::Colour(0xff141922), area.getX(),
      area.getBottom(), false);
  g.setGradientFill(grad);
  g.fillRoundedRectangle(area, rad);

  g.setColour(hover ? accentColor.withAlpha(0.65f) : juce::Colour(0xff333c4d));
  g.drawRoundedRectangle(area, rad, 1.0f);

  g.setColour(juce::Colours::white.withAlpha(down ? 0.04f : 0.12f));
  g.drawLine(area.getX() + 5.0f, area.getY() + 1.0f, area.getRight() - 5.0f,
             area.getY() + 1.0f, 1.0f);
}

void FunkyMooseLookAndFeel::drawButtonText(
    juce::Graphics &g, juce::TextButton &button,
    bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) {
  auto area = button.getLocalBounds().toFloat();
  const bool hover = shouldDrawButtonAsHighlighted;
  const bool down = shouldDrawButtonAsDown;

  const float fontSize =
      juce::jlimit(11.0f, 15.0f, area.getHeight() * 0.46f);
  g.setFont(juce::FontOptions(fontSize, juce::Font::bold));

  g.setColour(juce::Colours::black.withAlpha(0.65f));
  g.drawFittedText(button.getButtonText(),
                   area.translated(0.0f, 1.0f).toNearestInt(),
                   juce::Justification::centred, 1, 0.85f);
  g.setColour(juce::Colour(0xffeef1f6)
                  .withAlpha(down ? 1.0f : (hover ? 0.98f : 0.90f)));
  g.drawFittedText(button.getButtonText(), area.toNearestInt(),
                   juce::Justification::centred, 1, 0.85f);
}

void FunkyMooseLookAndFeel::drawBubble(juce::Graphics &g,
                                       juce::BubbleComponent &bubble,
                                       const juce::Point<float> &tip,
                                       const juce::Rectangle<float> &body) {
  juce::ignoreUnused(bubble, tip);
  g.setColour(juce::Colour(0xf011151d));
  g.fillRoundedRectangle(body, 6.0f);
  g.setColour(accentColor.withAlpha(0.45f));
  g.drawRoundedRectangle(body.reduced(0.5f), 6.0f, 1.1f);
}

juce::Font FunkyMooseLookAndFeel::getPopupMenuFont() {
  return juce::Font(juce::FontOptions(15.0f, juce::Font::bold));
}

void FunkyMooseLookAndFeel::drawPopupMenuItem(
    juce::Graphics &g, const juce::Rectangle<int> &area, bool isSeparator,
    bool isActive, bool isHighlighted, bool isTicked, bool hasSubMenu,
    const juce::String &text, const juce::String &shortcutKeyText,
    const juce::Drawable *icon, const juce::Colour *textColour) {
  juce::ignoreUnused(hasSubMenu, shortcutKeyText, icon, textColour);
  if (isSeparator) {
    auto r = area.reduced(8, 0);
    g.setColour(juce::Colours::white.withAlpha(0.08f));
    g.drawLine((float)r.getX(), (float)r.getCentreY(), (float)r.getRight(),
               (float)r.getCentreY(), 1.0f);
    return;
  }

  auto r = area.toFloat();
  if (isHighlighted && isActive) {
    g.setColour(accentColor.withAlpha(0.20f));
    g.fillRoundedRectangle(r.reduced(3.0f, 1.0f), 5.0f);
    g.setColour(accentColor.withAlpha(0.55f));
    g.drawRoundedRectangle(r.reduced(3.0f, 1.0f), 5.0f, 1.0f);
  }

  g.setColour(isHighlighted ? juce::Colours::white
                            : juce::Colour(0xffd7dde8).withAlpha(0.92f));
  const float fontSize = juce::jlimit(13.0f, 16.0f, r.getHeight() - 6.0f);
  g.setFont(juce::FontOptions(fontSize, juce::Font::bold));
  auto textRect = r.reduced(14.0f, 0.0f);
  g.drawFittedText(text, textRect.toNearestInt(),
                   juce::Justification::centredLeft, 1);

  if (isTicked) {
    auto tickRect = r.removeFromLeft(20.0f);
    g.setColour(accentColor);
    g.fillEllipse(tickRect.getCentreX() - 3.0f, tickRect.getCentreY() - 3.0f,
                  6.0f, 6.0f);
  }
}

void FunkyMooseLookAndFeel::drawPopupMenuSectionHeader(
    juce::Graphics &g, const juce::Rectangle<int> &area,
    const juce::String &sectionName) {
  g.setColour(accentColor.withAlpha(0.75f));
  const float fontSize =
      juce::jlimit(11.0f, 14.0f, (float)area.getHeight() * 0.45f);
  g.setFont(juce::FontOptions(fontSize, juce::Font::bold));
  g.drawFittedText(sectionName.toUpperCase(), area.reduced(12, 0),
                   juce::Justification::centredLeft, 1);
  g.setColour(juce::Colours::white.withAlpha(0.08f));
  g.drawLine((float)area.getX() + 8.0f, (float)area.getBottom() - 1.0f,
             (float)area.getRight() - 8.0f, (float)area.getBottom() - 1.0f,
             1.0f);
}

void FunkyMooseLookAndFeel::drawComboBox(juce::Graphics &g, int width,
                                         int height, bool isButtonDown,
                                         int buttonX, int buttonY, int buttonW,
                                         int buttonH, juce::ComboBox &box) {
  juce::ignoreUnused(box);
  const auto bounds =
      juce::Rectangle<float>(0.0f, 0.0f, (float)width, (float)height)
          .reduced(0.5f);

  juce::ColourGradient bg(juce::Colour(0xff10141b), bounds.getX(),
                          bounds.getY(), juce::Colour(0xff1b212c),
                          bounds.getX(), bounds.getBottom(), false);
  g.setGradientFill(bg);
  g.fillRoundedRectangle(bounds, 6.0f);

  g.setColour(isButtonDown ? accentColor : juce::Colour(0xff384254));
  g.drawRoundedRectangle(bounds, 6.0f, 1.1f);

  juce::Path arrow;
  const float ax = buttonX + buttonW * 0.5f;
  const float ay = buttonY + buttonH * 0.5f;
  const float as = buttonH * 0.18f;
  arrow.addTriangle(ax - as, ay - as * 0.45f, ax + as, ay - as * 0.45f, ax,
                    ay + as * 0.65f);
  g.setColour(accentColor.withAlpha(isButtonDown ? 1.0f : 0.85f));
  g.fillPath(arrow);
}
