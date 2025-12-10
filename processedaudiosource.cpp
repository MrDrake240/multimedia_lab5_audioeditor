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
    // ИЗМЕНЕНИЕ: Используем текущую позицию воспроизведения (в секундах) * частоту файла
    // Это дает точную позицию "того, что сейчас звучит", а не того, "что загружается в буфер"
    double currentPosSeconds = m_transportSource.getCurrentPosition();
    int fileSampleRate = m_mainWindow->GetFileSampleRate();

    // Вычисляем startSample для визуализации
    qsizetype startSample = static_cast<qsizetype>(currentPosSeconds * fileSampleRate);

    // 1. Получаем звук
    m_transportSource.getNextAudioBlock(bufferToFill);

    if (!m_mainWindow) return;

    // 2. Применяем эффекты
    if (m_mainWindow->IsNoiseReductionEnabled()) {
        m_mainWindow->ApplyNoiseReductionToBlock(*bufferToFill.buffer,
                                                 bufferToFill.startSample,
                                                 bufferToFill.numSamples);
    }

    m_mainWindow->ApplyEqualizerToBlock(*bufferToFill.buffer,
                                        bufferToFill.startSample,
                                        bufferToFill.numSamples);

    // 3. Отправляем на визуализацию с ПРАВИЛЬНЫМ startSample
    juce::AudioBuffer<float> processedChunk(bufferToFill.buffer->getArrayOfWritePointers(),
                                            bufferToFill.buffer->getNumChannels(),
                                            bufferToFill.startSample,
                                            bufferToFill.numSamples);

    m_mainWindow->AddProcessedBlockToVisualizer(startSample, processedChunk);
}
