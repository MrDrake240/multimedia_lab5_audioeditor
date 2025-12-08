#ifndef SPECTRUMWIDGET_H
#define SPECTRUMWIDGET_H

#include <QWidget>
#include <QVector>
#include <QColor>
#include <QTimer>
#include <juce_dsp/juce_dsp.h>
#include <juce_audio_basics/juce_audio_basics.h>

class SpectrumWidget : public QWidget
{
    Q_OBJECT

public:
    explicit SpectrumWidget(QWidget *parent = nullptr);
    ~SpectrumWidget() = default;

    void SetAudioData(const QVector<float>& samples, int sampleRate);
    void UpdateSpectrum(const juce::AudioBuffer<float>& buffer, int startSample, int numSamples);
    void Clear();

protected:
    void paintEvent(QPaintEvent *event) override;
    void timerEvent(QTimerEvent *event) override;

private:
    static constexpr int NUM_BANDS = 64;        // Количество полос (столбиков)
    static constexpr int FFT_ORDER = 11;        // 2^11 = 2048 точек FFT
    static constexpr int FFT_SIZE = 1 << FFT_ORDER;

    QVector<float> m_bandLevels;                // Уровни для каждой полосы
    QVector<float> m_bandPeaks;                 // Пиковые значения (для эффекта падающих пиков)
    QVector<float> m_bandDecay;                 // Скорость затухания пиков

    juce::dsp::FFT m_fft;
    juce::dsp::WindowingFunction<float> m_window;

    QVector<float> m_fftData;                   // Буфер для FFT
    int m_sampleRate;
    int m_timerId;

    QColor m_barColor;
    QColor m_peakColor;
    QColor m_backgroundColor;

    void ProcessFFT(const float* audioData, int numSamples);
    void UpdateBands();
    float MapFrequencyToBar(int barIndex);
};

#endif // SPECTRUMWIDGET_H
