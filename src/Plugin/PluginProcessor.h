#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

class YourEqPluginAudioProcessor : public juce::AudioProcessor
{
public:
    YourEqPluginAudioProcessor();
    ~YourEqPluginAudioProcessor() override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

#ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
#endif

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    bool hasEditor() const override;
    juce::AudioProcessorEditor* createEditor() override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

public:
    using APVTS = juce::AudioProcessorValueTreeState;
    APVTS apvts;

    static APVTS::ParameterLayout createParameterLayout();

private:
    void updateFilters();

    // 5-band stereo EQ: each band is a peak filter duplicated across channels
    using Filter = juce::dsp::IIR::Filter<float>;
    using Coeffs = juce::dsp::IIR::Coefficients<float>;

    juce::dsp::ProcessorDuplicator<Filter, Coeffs> band1, band2, band3, band4, band5;
    double currentSampleRate = 44100.0;

public:
    // ===== FFT Analyzer =====
    static constexpr int fftOrder = 11;               // 2^11 = 2048
    static constexpr int fftSize = 1 << fftOrder;
    static constexpr int numBins = fftSize / 2;

    juce::dsp::FFT fft{ fftOrder };
    juce::dsp::WindowingFunction<float> window{ (size_t)fftSize,
                                                 juce::dsp::WindowingFunction<float>::hann };

    std::array<float, fftSize> fifo{};
    int fifoIndex = 0;

    std::array<float, 2 * fftSize> fftData{};        // JUCE expects 2N storage
    std::array<float, numBins> magsA{}, magsB{};    // double buffer
    std::atomic<int> magsWhich{ 0 };                 // 0 -> A is latest, 1 -> B is latest

    double lastSampleRate = 44100.0;

    void pushNextSampleIntoFifo(float sample) noexcept;
    void computeFFT() noexcept;

public:
    void copySpectrumDb(float* dest, int destBins) const noexcept;
    double getLastSampleRate() const noexcept { return lastSampleRate; }
};