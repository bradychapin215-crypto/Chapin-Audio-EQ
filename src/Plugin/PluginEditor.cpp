#include "PluginEditor.h"

static void styleKnob(juce::Slider& s)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 18);
}

YourEqPluginAudioProcessorEditor::YourEqPluginAudioProcessorEditor(YourEqPluginAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p), spectrum(p)
{
    addAndMakeVisible(spectrum);
    setSize(940, 520);

    // Parameter IDs (must match your APVTS layout)
    const char* freqIds[numBands] = { "b1_freq", "b2_freq", "b3_freq", "b4_freq", "b5_freq" };
    const char* gainIds[numBands] = { "b1_gain", "b2_gain", "b3_gain", "b4_gain", "b5_gain" };
    const char* qIds[numBands] = { "b1_q",    "b2_q",    "b3_q",    "b4_q",    "b5_q" };

    for (int i = 0; i < numBands; ++i)
    {
        auto& b = bands[(size_t)i];

        b.title.setJustificationType(juce::Justification::centred);
        b.title.setText("Band " + juce::String(i + 1), juce::dontSendNotification);
        addAndMakeVisible(b.title);

        styleKnob(b.freq);
        styleKnob(b.gain);
        styleKnob(b.q);

        addAndMakeVisible(b.freq);
        addAndMakeVisible(b.gain);
        addAndMakeVisible(b.q);

        // Attach sliders to parameters
        b.freqAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, freqIds[i], b.freq);
        b.gainAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, gainIds[i], b.gain);
        b.qAttach = std::make_unique<SliderAttachment>(audioProcessor.apvts, qIds[i], b.q);
    }
}

YourEqPluginAudioProcessorEditor::~YourEqPluginAudioProcessorEditor() = default;

void YourEqPluginAudioProcessorEditor::paint(juce::Graphics& g)
{
    // Background
    g.fillAll(juce::Colour::fromRGB(40, 40, 40));

    // Layout reference
    auto bounds = getLocalBounds();

    // ----- Header -----
    constexpr int margin = 12;
    constexpr int headerH = 55;

    auto header = bounds.removeFromTop(headerH).reduced(margin, 8);

    // Optional: subtle header backing
    g.setColour(juce::Colours::black.withAlpha(0.20f));
    g.fillRoundedRectangle(header.toFloat(), 10.0f);

    const juce::String title = "Chapin Audio";

    // Pick a "cool" system font (fallback chain)
    juce::Font font;
    font = juce::Font(juce::FontOptions("Bahnschrift", 34.0f, juce::Font::bold));
    if (font.getTypefaceName().isEmpty())
        font = juce::Font(juce::FontOptions("Segoe UI", 34.0f, juce::Font::bold));
    if (font.getTypefaceName().isEmpty())
        font = juce::Font(juce::FontOptions("Arial", 34.0f, juce::Font::bold));

    font.setExtraKerningFactor(0.04f);

    // Shadow pass
    g.setFont(font);
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.drawText(title, header.translated(2, 2), juce::Justification::centredLeft);

    // Main text
    g.setColour(juce::Colours::white.withAlpha(0.92f));
    g.drawText(title, header, juce::Justification::centredLeft);

    // Divider
    g.setColour(juce::Colours::white.withAlpha(0.08f));
    g.drawLine((float)header.getX(),
        (float)header.getBottom(),
        (float)header.getRight(),
        (float)header.getBottom(),
        1.0f);
}

void YourEqPluginAudioProcessorEditor::resized()
{
    constexpr int margin = 12;
    constexpr int headerH = 55;
    constexpr int spectrumH = 220;
    constexpr int gapAfterSpectrum = 12;

    auto r = getLocalBounds().reduced(margin);

    // Header space (reserved for text drawn in paint)
    r.removeFromTop(headerH);

    // Spectrum
    spectrum.setBounds(r.removeFromTop(spectrumH));

    // Spacing
    r.removeFromTop(gapAfterSpectrum);

    // Bands area
    const int bandW = r.getWidth() / numBands;

    for (int i = 0; i < numBands; ++i)
    {
        auto bandArea = r.removeFromLeft(bandW).reduced(6);
        auto& b = bands[(size_t)i];

        b.title.setBounds(bandArea.removeFromTop(22));

        auto third = bandArea.getWidth() / 3;
        b.freq.setBounds(bandArea.removeFromLeft(third));
        b.gain.setBounds(bandArea.removeFromLeft(third));
        b.q.setBounds(bandArea);
    }
}
