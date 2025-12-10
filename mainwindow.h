#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QMutex>
#include <QQueue>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <QMediaPlayer>
#include <QMediaMetaData>
#include <QAudioOutput>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class WaveWidget;
class ProcessedAudioSource;

struct AudioBlockChunk {
    qsizetype startSample;
    QVector<QVector<float>> data;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    // Публичные методы для ProcessedAudioSource
    void ApplyEqualizerToBlock(juce::AudioBuffer<float>& buffer, int startSample, int numSamples);
    void ApplyNoiseReductionToBlock(juce::AudioBuffer<float>& buffer, int startSample, int numSamples);
    bool IsNoiseReductionEnabled() const { return m_noiseReductionEnabled; }
    void UpdateWaveWidget();
    void AddProcessedBlockToVisualizer(qsizetype startSample, const juce::AudioBuffer<float>& buffer);
    int GetFileSampleRate() const { return m_sampleRate; }

protected:
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void OnFileSelectClicked();
    void OnPlayStopToggled(bool checked);
    void OnStepPrevClicked();
    void OnStepPlusClicked();
    void OnTrackProgressChanged(int value);
    void OnVolumeChanged(int value);
    void OnEqualizerChanged();
    void OnNoiseReductionToggled(bool checked);
    void OnPlaybackTimerTick();
    void OnTrackSliderPressed();
    void OnTrackSliderReleased();
    void OnMetaDataReady();

private:
    Ui::MainWindow *ui;

    // Для метаданных
    QMediaPlayer* m_metaReaderPlayer;
    void GetMetaData(const QString& filePath);

    QQueue<AudioBlockChunk> m_visualQueue;
    QMutex m_visualMutex;

    // Аудио данные
    juce::AudioFormatManager m_formatManager;
    std::unique_ptr<juce::AudioFormatReaderSource> m_readerSource;
    juce::AudioTransportSource m_transportSource;
    std::unique_ptr<ProcessedAudioSource> m_processedSource;
    juce::AudioSourcePlayer m_sourcePlayer;
    juce::AudioDeviceManager m_deviceManager;

    // Буфер для обработанного аудио
    juce::AudioBuffer<float> m_audioBuffer;
    int m_sampleRate;
    int m_numChannels;
    qint64 m_totalSamples;

    // Noise Gate (шумовые ворота)
    bool m_noiseReductionEnabled;
    QMutex m_noiseMutex;

    juce::dsp::NoiseGate<float> m_noiseGate;
    juce::dsp::ProcessSpec m_noiseGateSpec;

    // Параметры Noise Gate
    float m_noiseGateThreshold;   // Порог в дБ (-60 дБ по умолчанию)
    float m_noiseGateRatio;       // Коэффициент подавления (10:1 по умолчанию)
    float m_noiseGateAttack;      // Время атаки в мс
    float m_noiseGateRelease;     // Время затухания в мс

    QTimer* m_playbackTimer;

    QString m_currentFilePath;
    float m_volume;
    bool m_isPlaying;
    bool m_wasPlayingBeforeSeeking;

    // Эквалайзер
    static constexpr int NUM_EQ_BANDS = 10;
    std::array<juce::dsp::IIR::Filter<float>, NUM_EQ_BANDS> m_equalizerFilters;
    juce::dsp::ProcessSpec m_audioSpec;
    QMutex m_equalizerMutex;

    void SetupConnections();
    void SetupAudio();
    void LoadAudioFile(const QString& filePath);
    void UpdateTimeLabels();
    void ApplyAudioProcessing();
    void ApplyEqualizer(juce::AudioBuffer<float>& buffer);
    void ApplyNoiseReduction(juce::AudioBuffer<float>& buffer);
    void ApplyVolume(juce::AudioBuffer<float>& buffer);
    QString FormatTime(double seconds);
    void ShowStatusMessage(const QString& message, int timeout = 3000);
};

#endif // MAINWINDOW_H
