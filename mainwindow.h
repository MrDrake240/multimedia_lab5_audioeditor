#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QVector>
#include <memory>
#include <juce_events/juce_events.h>
#include <juce_data_structures/juce_data_structures.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_dsp/juce_dsp.h>
//#include <rnnoise.h>
#define RNNOISE_ENABLED

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class WaveWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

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

private:
    Ui::MainWindow *ui;

    // Аудио данные
    juce::AudioFormatManager m_formatManager;
    std::unique_ptr<juce::AudioFormatReaderSource> m_readerSource;
    juce::AudioTransportSource m_transportSource;
    juce::AudioSourcePlayer m_sourcePlayer;
    juce::AudioDeviceManager m_deviceManager;

    // Буфер для обработанного аудио
    juce::AudioBuffer<float> m_audioBuffer;
    int m_sampleRate;
    int m_numChannels;
    qint64 m_totalSamples;

    // Эквалайзер
    static constexpr int NUM_EQ_BANDS = 10;
    std::array<juce::dsp::IIR::Filter<float>, NUM_EQ_BANDS> m_equalizerFilters;
    bool m_equalizerEnabled;
    juce::dsp::ProcessSpec m_audioSpec;

    // RNNoise
    //DenoiseState* m_denoiseState;
    bool m_noiseReductionEnabled;

    // UI таймер
    QTimer* m_playbackTimer;

    // Состояние
    QString m_currentFilePath;
    float m_volume;
    bool m_isPlaying;

    // Методы
    void SetupConnections();
    void SetupAudio();
    void LoadAudioFile(const QString& filePath);
    void UpdateTimeLabels();
    void ApplyAudioProcessing();
    void ApplyEqualizer(juce::AudioBuffer<float>& buffer);
    void ApplyNoiseReduction(juce::AudioBuffer<float>& buffer);
    void ApplyVolume(juce::AudioBuffer<float>& buffer);
    QString FormatTime(double seconds);
    void UpdateWaveWidget();
    void ShowStatusMessage(const QString& message, int timeout = 3000);
};
#endif // MAINWINDOW_H
