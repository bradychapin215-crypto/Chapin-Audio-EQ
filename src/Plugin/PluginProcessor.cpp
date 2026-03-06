#include "PluginProcessor.h"
#include "PluginEditor.h"

YourEqPluginAudioProcessor::YourEqPluginAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor(BusesProperties()
#if ! JucePlugin_IsMidiEffect
#if ! JucePlugin_IsSynth
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
#endif
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)
#endif
    )
#endif
    , apvts(*this, nullptr, "PARAMS", createParameterLayout())
{
}

YourEqPluginAudioProcessor::APVTS::ParameterLayout YourEqPluginAudioProcessor::createParameterLayout()
{
    APVTS::ParameterLayout layout;

    auto makeFreq = [](const char* id, const char* name, float minHz, float maxHz, float defaultHz)
        {
            juce::NormalisableRange<float> r(minHz, maxHz);
            r.setSkewForCentre((minHz + maxHz) * 0.5f); // decent feel; we can tune later
            return std::make_unique<juce::AudioParameterFloat>(id, name, r, defaultHz);
        };

    auto makeGain = [](const char* id, const char* name, float defaultDb)
        {
            return std::make_unique<juce::AudioParameterFloat>(id, name,
                juce::NormalisableRange<float>(-24.0f, 24.0f, 0.01f), defaultDb);
        };

    auto makeQ = [](const char* id, const char* name, float defaultQ)
        {
            return std::make_unique<juce::AudioParameterFloat>(id, name,
                juce::NormalisableRange<float>(0.1f, 10.0f, 0.01f), defaultQ);
        };

    // Band 1: 20–230
    layout.add(makeFreq("b1_freq", "B1 Freq", 20.0f, 230.0f, 100.0f));
    layout.add(makeGain("b1_gain", "B1 Gain", 0.0f));
    layout.add(makeQ("b1_q", "B1 Q", 0.7f));

    // Band 2: 230–800
    layout.add(makeFreq("b2_freq", "B2 Freq", 230.0f, 800.0f, 400.0f));
    layout.add(makeGain("b2_gain", "B2 Gain", 0.0f));
    layout.add(makeQ("b2_q", "B2 Q", 0.7f));

    // Band 3: 800–3000
    layout.add(makeFreq("b3_freq", "B3 Freq", 800.0f, 3000.0f, 1500.0f));
    layout.add(makeGain("b3_gain", "B3 Gain", 0.0f));
    layout.add(makeQ("b3_q", "B3 Q", 0.7f));

    // Band 4: 3000–6000
    layout.add(makeFreq("b4_freq", "B4 Freq", 3000.0f, 6000.0f, 4500.0f));
    layout.add(makeGain("b4_gain", "B4 Gain", 0.0f));
    layout.add(makeQ("b4_q", "B4 Q", 0.7f));

    // Band 5: 6000–10000 (you can change max to 20000 if you want “air”)
    layout.add(makeFreq("b5_freq", "B5 Freq", 6000.0f, 10000.0f, 8000.0f));
    layout.add(makeGain("b5_gain", "B5 Gain", 0.0f));
    layout.add(makeQ("b5_q", "B5 Q", 0.7f));

    return layout;
}

YourEqPluginAudioProcessor::~YourEqPluginAudioProcessor() = default;

const juce::String YourEqPluginAudioProcessor::getName() const { return JucePlugin_Name; }

bool YourEqPluginAudioProcessor::acceptsMidi() const { return false; }
bool YourEqPluginAudioProcessor::producesMidi() const { return false; }
bool YourEqPluginAudioProcessor::isMidiEffect() const { return false; }
double YourEqPluginAudioProcessor::getTailLengthSeconds() const { return 0.0; }

int YourEqPluginAudioProcessor::getNumPrograms() { return 1; }
int YourEqPluginAudioProcessor::getCurrentProgram() { return 0; }
void YourEqPluginAudioProcessor::setCurrentProgram(int) {}
const juce::String YourEqPluginAudioProcessor::getProgramName(int) { return {}; }
void YourEqPluginAudioProcessor::changeProgramName(int, const juce::String&) {}

void YourEqPluginAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    // ===== Analyzer needs this for Hz mapping =====
    lastSampleRate = sampleRate;          // (or rename to currentSampleRate and use that)
    currentSampleRate = sampleRate;

    // Reset analyzer FIFO so it starts clean
    fifoIndex = 0;
    std::fill(fifo.begin(), fifo.end(), 0.0f);
    std::fill(fftData.begin(), fftData.end(), 0.0f);
    std::fill(magsA.begin(), magsA.end(), -100.0f);
    std::fill(magsB.begin(), magsB.end(), -100.0f);
    magsWhich.store(0, std::memory_order_relaxed);

    // ===== Your existing DSP setup =====
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = (juce::uint32)samplesPerBlock;
    spec.numChannels = (juce::uint32)getTotalNumOutputChannels();

    band1.prepare(spec); band2.prepare(spec); band3.prepare(spec); band4.prepare(spec); band5.prepare(spec);
    band1.reset();        band2.reset();        band3.reset();        band4.reset();        band5.reset();

    updateFilters();
}
void YourEqPluginAudioProcessor::releaseResources() {}

#ifndef JucePlugin_PreferredChannelConfigurations
bool YourEqPluginAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

#if ! JucePlugin_IsSynth
    if (layouts.getMainInputChannelSet() != layouts.getMainOutputChannelSet())
        return false;
#endif

    return true;
}
#endif

void YourEqPluginAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{

    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    for (int i = 0; i < numSamples; ++i)
    {
        float mono = 0.0f;
        for (int ch = 0; ch < numChannels; ++ch)
            mono += buffer.getReadPointer(ch)[i];

        mono /= (float)juce::jmax(1, numChannels);

        pushNextSampleIntoFifo(mono);
    }


    // Keep output channels clean if input is mono, etc.
    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear(ch, 0, buffer.getNumSamples());

    updateFilters(); // later we’ll optimize + smooth to avoid zipper noise

    juce::dsp::AudioBlock<float> block(buffer);
    auto ctx = juce::dsp::ProcessContextReplacing<float>(block);

    band1.process(ctx);
    band2.process(ctx);
    band3.process(ctx);
    band4.process(ctx);
    band5.process(ctx);
}


bool YourEqPluginAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* YourEqPluginAudioProcessor::createEditor()
{
    return new YourEqPluginAudioProcessorEditor(*this);
}

void YourEqPluginAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void YourEqPluginAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new YourEqPluginAudioProcessor();
}

void YourEqPluginAudioProcessor::updateFilters()
{
    auto sr = (float)currentSampleRate;

    auto setPeak = [sr](juce::dsp::ProcessorDuplicator<Filter, Coeffs>& band,
        float freq, float q, float gainDb)
        {
            auto gainLin = juce::Decibels::decibelsToGain(gainDb);
            *band.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter(sr, freq, q, gainLin);
        };

    setPeak(band1, *apvts.getRawParameterValue("b1_freq"),
        *apvts.getRawParameterValue("b1_q"),
        *apvts.getRawParameterValue("b1_gain"));

    setPeak(band2, *apvts.getRawParameterValue("b2_freq"),
        *apvts.getRawParameterValue("b2_q"),
        *apvts.getRawParameterValue("b2_gain"));

    setPeak(band3, *apvts.getRawParameterValue("b3_freq"),
        *apvts.getRawParameterValue("b3_q"),
        *apvts.getRawParameterValue("b3_gain"));

    setPeak(band4, *apvts.getRawParameterValue("b4_freq"),
        *apvts.getRawParameterValue("b4_q"),
        *apvts.getRawParameterValue("b4_gain"));

    setPeak(band5, *apvts.getRawParameterValue("b5_freq"),
        *apvts.getRawParameterValue("b5_q"),
        *apvts.getRawParameterValue("b5_gain"));
}

void YourEqPluginAudioProcessor::pushNextSampleIntoFifo(float sample) noexcept
{
    if (fifoIndex == fftSize)
        return;

    fifo[(size_t)fifoIndex++] = sample;

    if (fifoIndex == fftSize)
        computeFFT();
}

void YourEqPluginAudioProcessor::computeFFT() noexcept
{
    // Copy FIFO into fftData (real), clear imaginary
    std::fill(fftData.begin(), fftData.end(), 0.0f);
    std::copy(fifo.begin(), fifo.end(), fftData.begin());

    // Window + FFT
    window.multiplyWithWindowingTable(fftData.data(), fftSize);
    fft.performFrequencyOnlyForwardTransform(fftData.data());

    // Convert to dB and write into the "back" buffer
    auto& back = (magsWhich.load(std::memory_order_relaxed) == 0) ? magsB : magsA;

    for (int i = 0; i < numBins; ++i)
    {
        // Normalization helps keep dB stable across fft sizes
        const float mag = fftData[(size_t)i] / (float)fftSize;
        back[(size_t)i] = juce::Decibels::gainToDecibels(mag, -100.0f); // [-100..0ish]
    }

    // Swap buffers atomically
    magsWhich.store(magsWhich.load() == 0 ? 1 : 0, std::memory_order_release);

    // Reset FIFO
    fifoIndex = 0;
}

void YourEqPluginAudioProcessor::copySpectrumDb(float* dest, int destBins) const noexcept
{
    const int n = juce::jmin(destBins, numBins);
    const auto& front = (magsWhich.load(std::memory_order_acquire) == 0) ? magsA : magsB;
    std::memcpy(dest, front.data(), (size_t)n * sizeof(float));
}