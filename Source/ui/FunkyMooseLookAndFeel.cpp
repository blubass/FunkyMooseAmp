#include "FunkyMooseLookAndFeel.h"

namespace {
const juce::Colour kBodyTop(0xff4b4c4a);
const juce::Colour kBodyBottom(0xff0a0b0c);
const juce::Colour kWellDark(0xff0b0e13);
} // namespace

FunkyMooseLookAndFeel::FunkyMooseLookAndFeel() {
  setColour(juce::TooltipWindow::textColourId, juce::Colour(0xffeef1f6));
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
  const float bodyR = outerR - (isMaster ? 12.0f : 10.0f);

  const float startAngle = juce::MathConstants<float>::pi * 0.75f;
  const float endAngle = juce::MathConstants<float>::pi * 2.25f;
  const float angle = startAngle + juce::jlimit(0.0f, 1.0f, sliderPos) *
                                       (endAngle - startAngle);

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

  const auto bodyRect =
      juce::Rectangle<float>(bodyR * 2.0f, bodyR * 2.0f).withCentre({cx, cy});
  const int cacheKey = width * 10000 + height * 2 + (isMaster ? 1 : 0);
  auto& cap = hardwareKnobs[cacheKey];
  if (cap.isNull()) {
    cap = juce::Image(juce::Image::ARGB, width * 2, height * 2, true);
    juce::Graphics capGraphics(cap);
    capGraphics.addTransform(juce::AffineTransform::translation(-(float)x, -(float)y).scaled(2.0f));
    // 4. Multi-stage cast 3D drop shadows (top-left studio key light)
    {
      juce::Path shadowPath;
      shadowPath.addEllipse(bodyRect);

      juce::DropShadow ambient(juce::Colours::black.withAlpha(0.78f), 10, {4, 6});
      ambient.drawForPath(capGraphics, shadowPath);

      juce::DropShadow tight(juce::Colours::black.withAlpha(0.94f), 3, {1, 3});
      tight.drawForPath(capGraphics, shadowPath);
    }

    // 5. Raised barrel sidewall: visible below the cap under top-left light.
    const int knurlCount = isMaster ? 72 : 54;
    const float skirtR = bodyR + 1.2f;
    {
      capGraphics.setGradientFill(juce::ColourGradient(
          juce::Colour(0xff565b58), cx - bodyR, cy - bodyR,
          juce::Colour(0xff060707), cx + bodyR, cy + bodyR + 4.0f, false));
      capGraphics.fillEllipse(juce::Rectangle<float>(skirtR * 2.0f, skirtR * 2.0f)
                        .withCentre({cx, cy + 5.0f}));

      for (int i = 0; i < knurlCount; ++i) {
        const float a =
            juce::MathConstants<float>::twoPi * (float)i / (float)knurlCount;
        const float light = 0.5f + 0.5f * std::cos(a + 2.35f);
        capGraphics.setColour(juce::Colours::white.withAlpha(0.045f + 0.25f * light));
        const float r1 = bodyR - 0.6f;
        const float r2 = skirtR + 0.6f;
        capGraphics.drawLine(cx + std::cos(a) * r1, cy + std::sin(a) * r1,
                   cx + std::cos(a) * r2, cy + std::sin(a) * r2 + 4.0f, 1.1f);
      }
    }

    // 6. Sculpted anodized aluminum body cap
    {
      juce::ColourGradient capGrad(kBodyTop, cx - bodyR * 0.55f,
                                   cy - bodyR * 0.6f, kBodyBottom,
                                   cx + bodyR * 0.65f, cy + bodyR * 0.7f, false);
      capGrad.addColour(0.35, juce::Colour(0xff343634));
      capGrad.addColour(0.70, juce::Colour(0xff191b1a));
      // A substantial chamfer around a convex face, rather than a flat disc.
      juce::ColourGradient chamfer(juce::Colour(0xffa4aaa5),
          cx - bodyR, cy - bodyR, juce::Colour(0xff060808),
          cx + bodyR * 0.65f, cy + bodyR, false);
      chamfer.addColour(0.35, juce::Colour(0xff4a504d));
      chamfer.addColour(0.65, juce::Colour(0xff121615));
      capGraphics.setGradientFill(chamfer);
      capGraphics.fillEllipse(bodyRect);
      const auto face = bodyRect.reduced(3.0f);
      capGraphics.setGradientFill(capGrad);
      capGraphics.fillEllipse(face);

      // Subtle concentric brushed rings
      const float capR = bodyR - 5.0f;
      for (float rr = capR; rr > 4.0f; rr -= 0.85f) {
        capGraphics.setColour(juce::Colours::white.withAlpha(0.028f));
        capGraphics.drawEllipse(
            juce::Rectangle<float>(rr * 2.0f, rr * 2.0f).withCentre({cx, cy}),
            0.5f);
      }

      // Specular top-left bevel highlight
      juce::ColourGradient rimHigh(juce::Colours::white.withAlpha(0.52f),
                                   cx - bodyR * 0.7f, cy - bodyR * 0.7f,
                                   juce::Colours::transparentWhite, cx, cy, true);
      capGraphics.setGradientFill(rimHigh);
      capGraphics.drawEllipse(bodyRect.reduced(0.6f), 1.2f);

      // Bottom-right dark bevel
      juce::ColourGradient rimDark(juce::Colours::transparentBlack, cx, cy,
                                   juce::Colours::black.withAlpha(0.85f),
                                   cx + bodyR * 0.75f, cy + bodyR * 0.75f, true);
      capGraphics.setGradientFill(rimDark);
      capGraphics.drawEllipse(bodyRect.reduced(0.6f), 1.2f);

      // Continuous convex illumination, with a reflected strip light clipped
      // to the face. Both are cached; rotation changes only the pointer.
      juce::ColourGradient dome(juce::Colours::white.withAlpha(0.22f),
                                cx - bodyR * 0.5f, cy - bodyR * 0.6f,
                                juce::Colours::transparentWhite,
                                cx + bodyR * 0.8f, cy + bodyR * 0.85f, true);
      capGraphics.setGradientFill(dome);
      capGraphics.fillEllipse(face);
      {
        juce::Graphics::ScopedSaveState save(capGraphics);
        juce::Path clip;
        clip.addEllipse(face);
        capGraphics.reduceClipRegion(clip);
        juce::ColourGradient strip(juce::Colours::transparentWhite,
            face.getX(), face.getY(), juce::Colours::transparentWhite,
            face.getRight(), face.getBottom(), false);
        strip.addColour(0.18, juce::Colours::transparentWhite);
        strip.addColour(0.28, juce::Colours::white.withAlpha(0.15f));
        strip.addColour(0.36, juce::Colours::white.withAlpha(0.025f));
        strip.addColour(0.50, juce::Colours::transparentWhite);
        capGraphics.setGradientFill(strip);
        capGraphics.fillRect(face);
      }

      // Recessed inner ring groove
      capGraphics.setColour(juce::Colours::black.withAlpha(0.45f));
      capGraphics.drawEllipse(bodyRect.reduced(3.6f), 1.0f);
    }

    ++knobCacheBuildCount;
  }
  g.setOpacity(1.0f); // Previous translucent well strokes must not dim the bitmap.
  g.drawImage(cap, fullBounds);

  // 0. Crisp radial tick marks around knob for instant readability
  {
    constexpr int numTicks = 21;
    const float tIn = outerR + 0.5f;
    const float tOut = outerR + 3.2f;
    for (int i = 0; i < numTicks; ++i) {
      const float frac = (float)i / (float)(numTicks - 1);
      const float a = startAngle + frac * (endAngle - startAngle);
      const bool lit = frac <= sliderPos + 0.01f;
      g.setColour(lit ? ledCol.withAlpha(0.9f)
                      : juce::Colours::white.withAlpha(i % 5 == 0 ? 0.70f : 0.42f));
      g.drawLine(cx + std::sin(a) * tIn, cy - std::cos(a) * tIn,
                 cx + std::sin(a) * tOut, cy - std::cos(a) * tOut,
                 (i % 5 == 0) ? 1.4f : 1.0f);
    }
  }

  // 2. Sunken 270-degree LED arc track
  const float trackThick = isMaster ? 3.1f : 2.3f;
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
    g.setColour(ledCol.withAlpha(0.07f));
    g.strokePath(activePath,
                 juce::PathStrokeType(trackThick + 3.5f,
                                      juce::PathStrokeType::curved,
                                      juce::PathStrokeType::rounded));
    g.setColour(ledCol.withAlpha(0.16f));
    g.strokePath(activePath,
                 juce::PathStrokeType(trackThick + 1.6f,
                                      juce::PathStrokeType::curved,
                                      juce::PathStrokeType::rounded));
    // Crisp LED core
    g.setColour(ledCol.brighter(0.15f));
    g.strokePath(activePath,
                 juce::PathStrokeType(trackThick,
                                      juce::PathStrokeType::curved,
                                      juce::PathStrokeType::rounded));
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
  const bool isAmber =
      (buttonName == "punchButton") || buttonName.containsIgnoreCase("auto")
      || (bool)button.getProperties()["hardwareRocker"];

  // Paint inside the actual hit target, including the compact header controls.
  auto r = button.getLocalBounds().toFloat().reduced(2.0f);
  const float rad = 6.0f;
  const juce::Colour accentCol = isAmber ? secondaryAccentColor : accentColor;

  // A crisp offset undercut avoids allocating/blur-rendering toggle shadows.
  g.setColour(juce::Colours::black.withAlpha(0.85f));
  g.fillRoundedRectangle(r.translated(1.0f, down ? 1.0f : 3.0f), rad);
  if (down)
    r = r.translated(0.0f, 1.0f);

  // Active outer ambient glow
  if (on) {
    g.setColour(accentCol.withAlpha(0.06f));
    g.fillRoundedRectangle(r.expanded(3.0f), rad + 2.5f);
  }

  // Raised chamfered button body
  juce::ColourGradient bodyGrad =
      on ? juce::ColourGradient(accentCol.withAlpha(0.28f), r.getX(), r.getY(),
                                juce::Colour(0xff141922), r.getX(),
                                r.getBottom(), false)
         : juce::ColourGradient(juce::Colour(0xff30312f), r.getX(), r.getY(),
                                juce::Colour(0xff111312), r.getX(),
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

  const bool secondary = (bool)button.getProperties()["secondaryControl"];
  const juce::String text = button.getButtonText().isNotEmpty()
                                ? button.getButtonText()
                                : (on ? "ON" : "OFF");
  g.setFont(juce::FontOptions(secondary ? 18.0f : 20.0f, juce::Font::bold));
  g.setColour(on ? accentCol.brighter(0.45f) : juce::Colour(0xffc7cfdb));
  // State is communicated by text as well as colour. Keyboard focus is visible.
  g.drawFittedText(text, r.reduced(3.0f, 0.0f).toNearestInt(),
                   juce::Justification::centred, 1, 0.9f);
  if (button.hasKeyboardFocus(false)) {
    g.setColour(juce::Colours::white.withAlpha(0.8f));
    g.drawRoundedRectangle(r.reduced(2.5f), rad - 1.0f, 1.2f);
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
  const bool selected = (bool)button.getProperties()["cabinetChoice"] && button.getToggleState();
  const bool secondary = (bool)button.getProperties()["secondaryControl"];
  const bool warm = (bool)button.getProperties()["warmControl"];
  const float rad = 6.0f;

  juce::ColourGradient grad(
      selected ? accentColor.withAlpha(0.25f) : down ? juce::Colour(0xff141820)
           : (hover ? juce::Colour(0xff3a403e) : juce::Colour(0xff2a302e)),
      area.getX(), area.getY(),
      down ? juce::Colour(0xff0d1016) : juce::Colour(0xff111514), area.getX(),
      area.getBottom(), false);
  g.setGradientFill(grad);
  g.fillRoundedRectangle(area, rad);

  g.setColour(warm ? secondaryAccentColor : selected ? accentColor : hover ? accentColor.withAlpha(0.65f) : juce::Colour(0xff555d59));
  g.drawRoundedRectangle(area, rad, secondary && !hover ? 0.6f : 1.0f);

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
  const bool selected = (bool)button.getProperties()["cabinetChoice"] && button.getToggleState();

  const bool secondary = (bool)button.getProperties()["secondaryControl"];
  const float fontSize = secondary ? 18.0f : 22.0f;
  g.setFont(juce::FontOptions(fontSize, juce::Font::bold));

  g.setColour(juce::Colours::black.withAlpha(0.65f));
  g.drawFittedText(button.getButtonText(),
                   area.translated(0.0f, 1.0f).toNearestInt(),
                   juce::Justification::centred, 1, 0.85f);
  g.setColour((selected ? accentColor : juce::Colour(secondary ? 0xffb7c1d0 : 0xffeef1f6))
                  .withAlpha(down || hover ? 1.0f : 0.95f));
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
  g.setColour(accentColor.withAlpha(0.75f));
  g.drawRoundedRectangle(body.reduced(0.5f), 6.0f, 1.1f);
}

juce::Font FunkyMooseLookAndFeel::getSliderPopupFont(juce::Slider &) {
  // The popup is parented to the unscaled editor: readable at 50% UI size too.
  return juce::Font(juce::FontOptions(17.0f, juce::Font::bold));
}

int FunkyMooseLookAndFeel::getSliderPopupPlacement(juce::Slider &) {
  return juce::BubbleComponent::above | juce::BubbleComponent::below;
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
