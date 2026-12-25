#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>

// ==============================================================================
// Custom LookAndFeel (Vintage Skirted Knobs & Chrome Toggle Switches)
// ==============================================================================
void Comp2ALookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                          float sliderPosProportional, float rotaryStartAngle,
                                          float rotaryEndAngle, juce::Slider&)
{
    const float cx = x + width * 0.5f;
    const float cy = y + height * 0.5f;
    const float outerRadius = juce::jmin (width, height) * 0.40f;
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // Engraved radial tick marks around the knob
    constexpr int numTicks = 11;
    for (int i = 0; i < numTicks; ++i)
    {
        const float frac = static_cast<float> (i) / static_cast<float> (numTicks - 1);
        const float tickAngle = rotaryStartAngle + frac * (rotaryEndAngle - rotaryStartAngle);
        const float innerR = outerRadius + 4.5f;
        const float outerR = (i % 5 == 0) ? (outerRadius + 11.5f) : (outerRadius + 8.5f);

        const float x1 = cx + std::sin (tickAngle) * innerR;
        const float y1 = cy - std::cos (tickAngle) * innerR;
        const float x2 = cx + std::sin (tickAngle) * outerR;
        const float y2 = cy - std::cos (tickAngle) * outerR;

        g.setColour (juce::Colour (0xFF0B2538).withAlpha (i % 5 == 0 ? 0.90f : 0.60f));
        g.drawLine (x1, y1, x2, y2, (i % 5 == 0) ? 2.0f : 1.3f);
    }

    // Soft cast shadow on faceplate
    g.setColour (juce::Colours::black.withAlpha (0.28f));
    g.fillEllipse (cx - outerRadius + 2.0f, cy - outerRadius + 5.5f,
                   outerRadius * 2.0f, outerRadius * 2.0f);

    // Outer chrome skirt bevel
    juce::ColourGradient skirtGrad (juce::Colour (0xFF3E4C57), cx - outerRadius, cy - outerRadius,
                                    juce::Colour (0xFF0E1419), cx + outerRadius, cy + outerRadius, false);
    g.setGradientFill (skirtGrad);
    g.fillEllipse (cx - outerRadius, cy - outerRadius, outerRadius * 2.0f, outerRadius * 2.0f);

    // Fluted ridges around black bakelite knob
    const float bodyRadius = outerRadius * 0.87f;
    constexpr int flutes = 18;
    g.setColour (juce::Colour (0xFF0A0F14).withAlpha (0.58f));
    for (int i = 0; i < flutes; ++i)
    {
        const float a = angle + (juce::MathConstants<float>::twoPi * i) / flutes;
        const float fx = cx + std::sin (a) * (outerRadius * 0.93f);
        const float fy = cy - std::cos (a) * (outerRadius * 0.93f);
        g.fillEllipse (fx - 2.2f, fy - 2.2f, 4.4f, 4.4f);
    }

    // Matte charcoal-black knob face
    juce::ColourGradient faceGrad (juce::Colour (0xFF364552), cx - bodyRadius * 0.5f, cy - bodyRadius * 0.6f,
                                   juce::Colour (0xFF121920), cx + bodyRadius * 0.6f, cy + bodyRadius * 0.6f, true);
    g.setGradientFill (faceGrad);
    g.fillEllipse (cx - bodyRadius, cy - bodyRadius, bodyRadius * 2.0f, bodyRadius * 2.0f);

    // Inner subtle highlight ring
    g.setColour (juce::Colour (0xFF8CC5E3).withAlpha (0.24f));
    g.drawEllipse (cx - bodyRadius + 1.5f, cy - bodyRadius + 1.5f,
                   (bodyRadius - 1.5f) * 2.0f, (bodyRadius - 1.5f) * 2.0f, 1.0f);

    // Brushed aluminum center cap
    const float capRadius = bodyRadius * 0.42f;
    juce::ColourGradient capGrad (juce::Colour (0xFFDDEBF5), cx - capRadius, cy - capRadius,
                                  juce::Colour (0xFF6A8396), cx + capRadius, cy + capRadius, false);
    g.setGradientFill (capGrad);
    g.fillEllipse (cx - capRadius, cy - capRadius, capRadius * 2.0f, capRadius * 2.0f);

    // High-contrast pointer line
    juce::Path pointer;
    pointer.addRoundedRectangle (-2.1f, -bodyRadius * 0.92f, 4.2f, bodyRadius * 0.50f, 1.7f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (cx, cy));
    g.setColour (juce::Colour (0xFFF4FAFF));
    g.fillPath (pointer);
}

void Comp2ALookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                          bool shouldDrawButtonAsHighlighted, bool)
{
    const auto bounds = button.getLocalBounds().toFloat();
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();
    const bool isOn = button.getToggleState();

    // Base shadow
    g.setColour (juce::Colours::black.withAlpha (0.24f));
    g.fillEllipse (cx - 14.0f, cy - 12.0f, 28.0f, 28.0f);

    // Outer hex nut ring
    juce::ColourGradient nutGrad (juce::Colour (0xFFE9F2F7), cx - 12.0f, cy - 12.0f,
                                  juce::Colour (0xFF6D808E), cx + 12.0f, cy + 12.0f, false);
    g.setGradientFill (nutGrad);
    g.fillEllipse (cx - 13.0f, cy - 13.0f, 26.0f, 26.0f);

    // Dark recessed collar
    g.setColour (juce::Colour (0xFF1A2833));
    g.fillEllipse (cx - 8.5f, cy - 8.5f, 17.0f, 17.0f);

    // Chrome toggle bat pointing UP when true, DOWN when false
    const float tipY = isOn ? (cy - 21.0f) : (cy + 21.0f);
    const float tipR = 6.0f;

    // Bat shadow
    g.setColour (juce::Colours::black.withAlpha (0.28f));
    g.drawLine (cx + 2.0f, cy + 2.0f, cx + 2.0f, tipY + 2.0f, 5.8f);

    // Bat shaft
    g.setColour (shouldDrawButtonAsHighlighted ? juce::Colour (0xFFFFFFFF) : juce::Colour (0xFFDDE7EE));
    g.drawLine (cx, cy, cx, tipY, 5.3f);

    // Rounded chrome tip
    juce::ColourGradient tipGrad (juce::Colours::white, cx - 3.0f, tipY - 3.0f,
                                  juce::Colour (0xFF7B8E9C), cx + tipR, tipY + tipR, true);
    g.setGradientFill (tipGrad);
    g.fillEllipse (cx - tipR, tipY - tipR, tipR * 2.0f, tipR * 2.0f);
}

// ==============================================================================
// Vintage Illuminated Backlit VU Meter (Authentic Non-Linear Scale)
// ==============================================================================
void VuMeterComponent::setGainReductionDb (float newGrDb)
{
    if (std::abs (newGrDb - displayedGrDb) > 0.02f)
    {
        displayedGrDb = juce::jlimit (0.0f, 24.0f, newGrDb);
        repaint();
    }
}

void VuMeterComponent::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // Outer metallic dark bezel with shadow
    g.setColour (juce::Colours::black.withAlpha (0.30f));
    g.fillRoundedRectangle (bounds.translated (0.0f, 3.0f), 10.0f);

    juce::ColourGradient bezelGrad (juce::Colour (0xFF2D3942), 0.0f, 0.0f,
                                    juce::Colour (0xFF10161B), 0.0f, bounds.getHeight(), false);
    g.setGradientFill (bezelGrad);
    g.fillRoundedRectangle (bounds, 9.0f);

    g.setColour (juce::Colour (0xFF9CD4F0).withAlpha (0.35f));
    g.drawRoundedRectangle (bounds.reduced (1.0f), 8.5f, 1.2f);

    // Warm cream backlit dial window
    const auto dial = bounds.reduced (10.0f, 10.0f);
    g.saveState();
    juce::Path clipPath;
    clipPath.addRoundedRectangle (dial, 5.0f);
    g.reduceClipRegion (clipPath);

    juce::ColourGradient dialGrad (juce::Colour (0xFFFFF6DC), dial.getCentreX(), dial.getY() + dial.getHeight() * 0.35f,
                                   juce::Colour (0xFFE3C485), dial.getCentreX(), dial.getBottom() + 18.0f, true);
    g.setGradientFill (dialGrad);
    g.fillRect (dial);

    // Classic wide VU arc geometry
    const float pivotX = dial.getCentreX();
    const float pivotY = dial.getBottom() + 38.0f;
    const float arcRadius = dial.getHeight() + 8.0f;

    // Non-linear piecewise interpolation matching classic analog VU meter spacing
    auto dbToAngle = [] (float meterVal) -> float
    {
        constexpr int numStops = 8;
        constexpr float vals[numStops]   = { -20.0f, -10.0f, -7.0f, -5.0f, -3.0f, -1.0f,  0.0f,  3.0f };
        constexpr float angles[numStops] = { -0.66f, -0.44f, -0.27f, -0.12f, 0.04f, 0.20f, 0.32f, 0.56f };

        if (meterVal <= vals[0])
            return angles[0];
        if (meterVal >= vals[numStops - 1])
            return angles[numStops - 1];

        for (int i = 0; i < numStops - 1; ++i)
        {
            if (meterVal >= vals[i] && meterVal <= vals[i + 1])
            {
                const float t = (meterVal - vals[i]) / (vals[i + 1] - vals[i]);
                return angles[i] + t * (angles[i + 1] - angles[i]);
            }
        }
        return angles[6];
    };

    // Black arc (-20 to 0)
    juce::Path blackArc;
    blackArc.addCentredArc (pivotX, pivotY, arcRadius, arcRadius, 0.0f,
                            dbToAngle (-20.0f), dbToAngle (0.0f), true);
    g.setColour (juce::Colour (0xFF2B2216));
    g.strokePath (blackArc, juce::PathStrokeType (1.8f));

    // Red VU arc (0 to +3)
    juce::Path redArc;
    redArc.addCentredArc (pivotX, pivotY, arcRadius, arcRadius, 0.0f,
                          dbToAngle (0.0f), dbToAngle (3.0f), true);
    g.setColour (juce::Colour (0xFFC23029));
    g.strokePath (redArc, juce::PathStrokeType (3.0f));

    // Scale tick marks and numerals
    const struct Tick { float val; const char* label; bool red; } ticks[] = {
        { -20.0f, "20", false },
        { -10.0f, "10", false },
        {  -7.0f, "7",  false },
        {  -5.0f, "5",  false },
        {  -3.0f, "3",  false },
        {  -1.0f, "1",  false },
        {   0.0f, "0",  false },
        {   3.0f, "+3", true  }
    };

    g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
    for (const auto& t : ticks)
    {
        const float a = dbToAngle (t.val);
        const float x1 = pivotX + std::sin (a) * (arcRadius - 4.0f);
        const float y1 = pivotY - std::cos (a) * (arcRadius - 4.0f);
        const float x2 = pivotX + std::sin (a) * (arcRadius + 7.0f);
        const float y2 = pivotY - std::cos (a) * (arcRadius + 7.0f);

        g.setColour (t.red ? juce::Colour (0xFFC23029) : juce::Colour (0xFF2B2216));
        g.drawLine (x1, y1, x2, y2, t.val == 0.0f ? 2.2f : 1.5f);

        const float lx = pivotX + std::sin (a) * (arcRadius - 17.5f);
        const float ly = pivotY - std::cos (a) * (arcRadius - 17.5f);
        g.drawText (t.label, static_cast<int> (lx - 14.0f), static_cast<int> (ly - 8.0f),
                    28, 16, juce::Justification::centred);
    }

    // Center legend inside dial
    g.setColour (juce::Colour (0xFF3E301F));
    g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    g.drawText ("GR  dB", static_cast<int> (dial.getX()), static_cast<int> (dial.getCentreY() + 14.0f),
                static_cast<int> (dial.getWidth()), 18, juce::Justification::centred);

    g.setColour (juce::Colour (0xFF7B633F));
    g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
    g.drawText ("TAKASHI.G AUDIO", static_cast<int> (dial.getX()), static_cast<int> (dial.getBottom() - 21.0f),
                static_cast<int> (dial.getWidth()), 14, juce::Justification::centred);

    // Moving mechanical needle (0 dB GR rests at 0; compression swings left toward -20)
    const float needleAngle = dbToAngle (-displayedGrDb);
    const float tipLen = arcRadius + 10.0f;

    const float sx = pivotX + 3.0f + std::sin (needleAngle) * tipLen;
    const float sy = pivotY + 2.0f - std::cos (needleAngle) * tipLen;
    g.setColour (juce::Colour (0xFF4A371E).withAlpha (0.28f));
    g.drawLine (pivotX + 3.0f, pivotY + 2.0f, sx, sy, 2.2f);

    const float nx = pivotX + std::sin (needleAngle) * tipLen;
    const float ny = pivotY - std::cos (needleAngle) * tipLen;
    g.setColour (juce::Colour (0xFF1C1712));
    g.drawLine (pivotX, pivotY, nx, ny, 2.0f);

    const float rx = pivotX + std::sin (needleAngle) * (tipLen - 16.0f);
    const float ry = pivotY - std::cos (needleAngle) * (tipLen - 16.0f);
    g.setColour (juce::Colour (0xFFC23029));
    g.drawLine (rx, ry, nx, ny, 2.2f);

    // Subtle glass reflection across upper dial
    juce::ColourGradient glassGrad (juce::Colours::white.withAlpha (0.22f), dial.getX(), dial.getY(),
                                    juce::Colours::white.withAlpha (0.0f), dial.getX(), dial.getCentreY(), false);
    g.setGradientFill (glassGrad);
    g.fillRect (dial.withHeight (dial.getHeight() * 0.45f));

    // Inner recessed frame shadow
    g.setColour (juce::Colours::black.withAlpha (0.30f));
    g.drawRoundedRectangle (dial.reduced (0.5f), 5.0f, 3.0f);

    g.restoreState();
}

// ==============================================================================
// Main Plugin Editor (Sky Blue Anodized Faceplate)
// ==============================================================================
Comp2AAudioProcessorEditor::Comp2AAudioProcessorEditor (Comp2AAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&customLookAndFeel);
    addAndMakeVisible (vuMeter);

    auto setupKnob = [this] (juce::Slider& s, const char* tooltipText)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                               juce::MathConstants<float>::pi * 2.75f, true);
        s.setTooltip (tooltipText);
        addAndMakeVisible (s);
    };

    setupKnob (gainSlider, "Output makeup gain (0 to +24 dB)");
    setupKnob (peakReductionSlider, "Amount of optical compression");

    modeToggle.setButtonText ({});
    modeToggle.onClick = [this] { repaint(); };
    addAndMakeVisible (modeToggle);

    bypassToggle.setButtonText ({});
    bypassToggle.onClick = [this] { repaint(); };
    addAndMakeVisible (bypassToggle);

    auto setupReadout = [this] (juce::Label& lbl)
    {
        lbl.setJustificationType (juce::Justification::centred);
        lbl.setFont (juce::Font (juce::FontOptions (12.5f, juce::Font::bold)));
        lbl.setColour (juce::Label::textColourId, juce::Colour (0xFF0A2233));
        lbl.setColour (juce::Label::backgroundColourId, juce::Colour (0x38FFFFFF));
        addAndMakeVisible (lbl);
    };

    setupReadout (gainValueLabel);
    setupReadout (prValueLabel);

    gainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.apvts, Comp2AAudioProcessor::kGainId, gainSlider);
    prAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.apvts, Comp2AAudioProcessor::kPeakReductionId, peakReductionSlider);
    modeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.apvts, Comp2AAudioProcessor::kLimitModeId, modeToggle);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.apvts, Comp2AAudioProcessor::kBypassId, bypassToggle);

    setSize (720, 300);
    startTimerHz (30);
}

Comp2AAudioProcessorEditor::~Comp2AAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void Comp2AAudioProcessorEditor::timerCallback()
{
    // Analog VU needle inertia (fast push left, smooth damped return)
    const float targetGr = audioProcessor.getCurrentGainReductionDb();
    const float coeff = (targetGr > smoothedMeterGr) ? 0.45f : 0.14f;
    smoothedMeterGr += (targetGr - smoothedMeterGr) * coeff;
    vuMeter.setGainReductionDb (smoothedMeterGr);

    const float gDb = static_cast<float> (gainSlider.getValue()) * 0.24f;
    const auto gText = "+" + juce::String (gDb, 1) + " dB";
    if (gText != lastGainText)
    {
        lastGainText = gText;
        gainValueLabel.setText (gText, juce::dontSendNotification);
    }

    const auto pText = juce::String (static_cast<int> (std::round (peakReductionSlider.getValue()))) + " %";
    if (pText != lastPrText)
    {
        lastPrText = pText;
        prValueLabel.setText (pText, juce::dontSendNotification);
    }

    const bool curLimit  = modeToggle.getToggleState();
    const bool curBypass = bypassToggle.getToggleState();
    if (curLimit != lastLimitState || curBypass != lastBypassState)
    {
        lastLimitState  = curLimit;
        lastBypassState = curBypass;
        repaint();
    }
}

void Comp2AAudioProcessorEditor::drawScrew (juce::Graphics& g, float cx, float cy, float r) const
{
    g.setColour (juce::Colours::black.withAlpha (0.25f));
    g.fillEllipse (cx - r + 1.0f, cy - r + 1.5f, r * 2.0f, r * 2.0f);

    juce::ColourGradient metal (juce::Colour (0xFFF0F8FD), cx - r, cy - r,
                                juce::Colour (0xFF5C7282), cx + r, cy + r, false);
    g.setGradientFill (metal);
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);

    g.setColour (juce::Colour (0xFF2B3B47));
    g.drawLine (cx - r * 0.55f, cy - r * 0.2f, cx + r * 0.55f, cy + r * 0.2f, 1.8f);
    g.drawLine (cx - r * 0.2f, cy + r * 0.55f, cx + r * 0.2f, cy - r * 0.55f, 1.8f);
}

void Comp2AAudioProcessorEditor::drawJewelLamp (juce::Graphics& g, float cx, float cy, float r, bool isOn) const
{
    if (isOn)
    {
        juce::ColourGradient glow (juce::Colour (0xFFFF884D).withAlpha (0.55f), cx, cy,
                                   juce::Colour (0xFFFF884D).withAlpha (0.0f), cx + r * 2.6f, cy, true);
        g.setGradientFill (glow);
        g.fillEllipse (cx - r * 2.6f, cy - r * 2.6f, r * 5.2f, r * 5.2f);
    }

    g.setColour (juce::Colour (0xFF23323D));
    g.fillEllipse (cx - r - 2.5f, cy - r - 2.5f, (r + 2.5f) * 2.0f, (r + 2.5f) * 2.0f);

    if (isOn)
    {
        juce::ColourGradient lamp (juce::Colour (0xFFFFE7A8), cx - r * 0.3f, cy - r * 0.3f,
                                   juce::Colour (0xFFE0482A), cx + r * 0.7f, cy + r * 0.7f, true);
        g.setGradientFill (lamp);
    }
    else
    {
        juce::ColourGradient lamp (juce::Colour (0xFF6B352D), cx - r * 0.3f, cy - r * 0.3f,
                                   juce::Colour (0xFF291412), cx + r * 0.7f, cy + r * 0.7f, true);
        g.setGradientFill (lamp);
    }
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
}

void Comp2AAudioProcessorEditor::paint (juce::Graphics& g)
{
    const float w = static_cast<float> (getWidth());
    const float h = static_cast<float> (getHeight());

    // Sky-blue anodized brushed aluminum faceplate gradient
    juce::ColourGradient bgGrad (juce::Colour (0xFF83C9EE), 0.0f, 0.0f,
                                 juce::Colour (0xFF4B9ECD), 0.0f, h, false);
    bgGrad.addColour (0.48, juce::Colour (0xFF66B6E3));
    g.setGradientFill (bgGrad);
    g.fillAll();

    // Subtle horizontal brushed-metal texture
    for (int y = 0; y < getHeight(); y += 2)
    {
        const float alpha = ((y * 37) % 11 < 5) ? 0.032f : 0.022f;
        g.setColour (((y / 2) % 2 == 0) ? juce::Colours::white.withAlpha (alpha)
                                        : juce::Colour (0xFF0A2A42).withAlpha (alpha));
        g.drawHorizontalLine (y, 0.0f, w);
    }

    // Top & bottom thin dark bevel bars
    g.setColour (juce::Colour (0xFF0D2D45));
    g.fillRect (0.0f, 0.0f, w, 4.0f);
    g.fillRect (0.0f, h - 4.0f, w, 4.0f);

    // Top silkscreen header
    g.setColour (juce::Colour (0xFF0A2233));
    g.fillRect (0.0f, 4.0f, w, 38.0f);

    g.setColour (juce::Colour (0xFFE9F6FF));
    g.setFont (juce::Font (juce::FontOptions (15.5f, juce::Font::bold)));
    g.drawText ("TAKASHI.G AUDIO", 26, 4, 260, 38, juce::Justification::centredLeft);

    g.setColour (juce::Colour (0xFF8CD0F5));
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText ("ELECTRO-OPTICAL LEVELING AMPLIFIER", 380, 4, 314, 38, juce::Justification::centredRight);

    // Crisp engraved inner faceplate border
    g.setColour (juce::Colour (0xFF0B2538).withAlpha (0.45f));
    g.drawRoundedRectangle (18.0f, 52.0f, w - 36.0f, h - 80.0f, 8.0f, 1.4f);

    // Four realistic corner screws
    drawScrew (g, 34.0f, 68.0f, 7.5f);
    drawScrew (g, w - 34.0f, 68.0f, 7.5f);
    drawScrew (g, 34.0f, h - 44.0f, 7.5f);
    drawScrew (g, w - 34.0f, h - 44.0f, 7.5f);

    // Center dark nameplate badge under VU meter
    const juce::Rectangle<float> badge (296.0f, 224.0f, 128.0f, 34.0f);
    g.setColour (juce::Colour (0xFF0A2233));
    g.fillRoundedRectangle (badge, 6.0f);
    g.setColour (juce::Colour (0xFFB2E2FA));
    g.drawRoundedRectangle (badge, 6.0f, 1.0f);
    g.setColour (juce::Colour (0xFFF4FAFF));
    g.setFont (juce::Font (juce::FontOptions (18.0f, juce::Font::bold)));
    g.drawText ("COMP 2A", badge.toNearestInt(), juce::Justification::centred);

    // Knob labels (clean clearance above radial ticks)
    g.setColour (juce::Colour (0xFF0B2538));
    g.setFont (juce::Font (juce::FontOptions (13.5f, juce::Font::bold)));
    g.drawText ("GAIN", 110, 66, 120, 20, juce::Justification::centred);
    g.drawText ("PEAK REDUCTION", 470, 66, 160, 20, juce::Justification::centred);

    // Toggle switch labels
    const bool isLimit = modeToggle.getToggleState();
    g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
    g.setColour (isLimit ? juce::Colour (0xFFA61F1C) : juce::Colour (0xFF0B2538).withAlpha (0.65f));
    g.drawText ("LIMIT", 30, 114, 76, 16, juce::Justification::centred);
    g.setColour (! isLimit ? juce::Colour (0xFF072B45) : juce::Colour (0xFF0B2538).withAlpha (0.60f));
    g.drawText ("COMPRESS", 30, 200, 76, 16, juce::Justification::centred);

    const bool isBypassed = bypassToggle.getToggleState();
    g.setColour (isBypassed ? juce::Colour (0xFFA61F1C) : juce::Colour (0xFF0B2538).withAlpha (0.55f));
    g.drawText ("BYPASS", 614, 114, 76, 16, juce::Justification::centred);
    g.setColour (! isBypassed ? juce::Colour (0xFF072B45) : juce::Colour (0xFF0B2538).withAlpha (0.55f));
    g.drawText ("ACTIVE", 614, 200, 76, 16, juce::Justification::centred);

    // Warm jewel pilot lamp above bypass switch
    drawJewelLamp (g, 652.0f, 84.0f, 8.5f, ! isBypassed);

    // Bottom footer strip
    g.setColour (juce::Colour (0xFF0A2233).withAlpha (0.78f));
    g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    g.drawText ("COMP 2A  |  CUSTOM SERIES  |  TAKASHI.G AUDIO",
                0, static_cast<int> (h) - 26, static_cast<int> (w), 20,
                juce::Justification::centred);
}

void Comp2AAudioProcessorEditor::resized()
{
    vuMeter.setBounds (245, 64, 230, 148);

    gainSlider.setBounds (114, 100, 112, 112);
    peakReductionSlider.setBounds (494, 100, 112, 112);

    gainValueLabel.setBounds (134, 222, 72, 22);
    prValueLabel.setBounds (514, 222, 72, 22);

    modeToggle.setBounds (44, 132, 48, 66);
    bypassToggle.setBounds (628, 132, 48, 66);
}
