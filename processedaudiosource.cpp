#include "processedaudiosource.h"
#include "mainwindow.h"

ProcessedAudioSource::ProcessedAudioSource(juce::AudioTransportSource& transport, MainWindow* window)
    : m_transportSource(transport)
    , m_mainWindow(window)
    , m_tempBuffer(2, 512)
{
}

void ProcessedAudioSource::prepareToPlay(int samplesPerBlockExpected, double sampleRate)
{
    m_transportSource.prepareToPlay(samplesPerBlockExpected, sampleRate);
    m_tempBuffer.setSize(2, samplesPerBlockExpected);
}

void ProcessedAudioSource::releaseResources()
{
    m_transportSource.releaseResources();
}

void ProcessedAudioSource::getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill)
{
    // Получаем оригинальный звук из транспорта
    m_transportSource.getNextAudioBlock(bufferToFill);

    if (!m_mainWindow)
        return;

    if (m_mainWindow->IsNoiseReductionEnabled())
    {
        m_mainWindow->ApplyNoiseReductionToBlock(*bufferToFill.buffer,
                                                 bufferToFill.startSample,
                                                 bufferToFill.numSamples);
    }

    // Применяем эквалайзер
    m_mainWindow->ApplyEqualizerToBlock(*bufferToFill.buffer,
                                        bufferToFill.startSample,
                                        bufferToFill.numSamples);
}
