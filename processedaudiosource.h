#ifndef PROCESSEDAUDIOSOURCE_H
#define PROCESSEDAUDIOSOURCE_H

//#include "spectrumwidget.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>

// Forward declaration
class MainWindow;

class ProcessedAudioSource : public juce::AudioSource
{
public:
    ProcessedAudioSource(juce::AudioTransportSource& transport, MainWindow* window);
    ~ProcessedAudioSource() override = default;

    // Переопределенные методы AudioSource
    void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;
    void releaseResources() override;
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill) override;

private:
    juce::AudioTransportSource& m_transportSource;
    MainWindow* m_mainWindow;
    juce::AudioBuffer<float> m_tempBuffer;
};

#endif // PROCESSEDAUDIOSOURCE_H
