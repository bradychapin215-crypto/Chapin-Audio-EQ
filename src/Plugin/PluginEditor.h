#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"


class SpectrumComponent : public juce::Component, private juce::Timer
{

static constexpr int margin = 12;
static constexpr int headerH = 48;   // give it room so it doesn't clip
static constexpr int spectrumH = 220;


public:
    explicit SpectrumComponent(YourEqPluginAudioProcessor& p)
        : proc(p)
    {
        spectrum.fill(-100.0f);
        startTimerHz(30); // 30 FPS UI refresh
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colours::black);

        auto r = getLocalBounds().toFloat().reduced(8);

        // Border
        g.setColour(juce::Colours::white.withAlpha(0.15f));
        g.drawRect(r);

        // Shared mapping helpers (DEFINE ONCE)
        const float minF = 20.0f, maxF = 20000.0f;

        auto xForFreq = [&](float f)
            {
                f = juce::jlimit(minF, maxF, f);
                const float norm = std::log10(f / minF) / std::log10(maxF / minF); // 0..1
                return r.getX() + norm * r.getWidth();
            };

        auto yForDb = [&](float db)
            {
                db = juce::jlimit(-100.0f, 0.0f, db);
                const float norm = (db + 100.0f) / 100.0f; // 0..1
                return r.getBottom() - norm * r.getHeight();
            };

        // Grid + labels
        g.setFont(12.0f);
        g.setColour(juce::Colours::white.withAlpha(0.25f));

        // dB ticks
        const float dbTicks[] = { 0.0f, -12.0f, -24.0f, -48.0f, -72.0f, -96.0f };
        for (float db : dbTicks)
        {
            const float y = yForDb(db);
            g.drawHorizontalLine((int)y, r.getX(), r.getRight());

            g.drawText(juce::String((int)db) + " dB",
                (int)r.getX() + 4, (int)(y - 8), 60, 16,
                juce::Justification::left);
        }

        // frequency ticks
        const float freqTicks[] = { 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000 };
        for (float f : freqTicks)
        {
            const float x = xForFreq(f);
            g.drawVerticalLine((int)x, r.getY(), r.getBottom());

            juce::String label = (f >= 1000.0f) ? (juce::String((int)(f / 1000.0f)) + "k")
                : juce::String((int)f);

            // draw inside the box near the bottom so it doesn't clip
            g.drawText(label,
                (int)(x - 16), (int)(r.getBottom() - 18), 32, 16,
                juce::Justification::centred);
        }

        // Spectrum line
        juce::Path path;
        const double sr = proc.getLastSampleRate();

        bool started = false;
        for (int i = 1; i < (int)spectrum.size(); ++i)
        {
            const float freq = (float)i * (float)sr / (float)YourEqPluginAudioProcessor::fftSize;
            if (freq < minF || freq > maxF) continue;

            const float x = xForFreq(freq);
            const float y = yForDb(spectrum[(size_t)i]);

            if (!started)
            {
                path.startNewSubPath(x, y);
                started = true;
            }
            else
            {
                path.lineTo(x, y);
            }
        }

        g.setColour(juce::Colours::lime);
        g.strokePath(path, juce::PathStrokeType(2.0f));
    }

private:
    void timerCallback() override
    {
        proc.copySpectrumDb(spectrum.data(), (int)spectrum.size());
        repaint();
    }

    YourEqPluginAudioProcessor& proc;
    std::array<float, YourEqPluginAudioProcessor::numBins> spectrum{};
};


class YourEqPluginAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit YourEqPluginAudioProcessorEditor(YourEqPluginAudioProcessor&);
    ~YourEqPluginAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    YourEqPluginAudioProcessor& audioProcessor;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;

    struct BandUI
    {
        juce::Label title;

        juce::Slider freq;
        juce::Slider gain;
        juce::Slider q;

        std::unique_ptr<SliderAttachment> freqAttach;
        std::unique_ptr<SliderAttachment> gainAttach;
        std::unique_ptr<SliderAttachment> qAttach;
    };
    SpectrumComponent spectrum;
    static constexpr int numBands = 5;
    std::array<BandUI, numBands> bands;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(YourEqPluginAudioProcessorEditor)
};




