#include "spectrumwidget.h"
#include <QPainter>
#include <cmath>

SpectrumWidget::SpectrumWidget(QWidget *parent)
    : QWidget(parent)
    , m_fft(FFT_ORDER)
    , m_window(FFT_SIZE, juce::dsp::WindowingFunction<float>::hann)
    , m_sampleRate(44100)
    , m_barColor(QColor(100, 180, 255))      // Голубой
    , m_peakColor(QColor(255, 255, 255))     // Белый для пиков
    , m_backgroundColor(QColor(0, 0, 0))      // Черный фон как на картинке
{
    setMinimumHeight(200);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    // Инициализация массивов
    m_bandLevels.fill(0.0f, NUM_BANDS);
    m_bandPeaks.fill(0.0f, NUM_BANDS);
    m_bandDecay.fill(0.0f, NUM_BANDS);
    m_fftData.resize(FFT_SIZE * 2, 0.0f);

    // Таймер для обновления анимации падающих пиков
    m_timerId = startTimer(30); // ~33 FPS
}

void SpectrumWidget::SetAudioData(const QVector<float>& samples, int sampleRate)
{
    m_sampleRate = sampleRate;

    // Анализируем начало аудио для статичного спектра
    if (samples.size() >= FFT_SIZE)
    {
        ProcessFFT(samples.constData(), FFT_SIZE);
    }

    update();
}

void SpectrumWidget::UpdateSpectrum(const juce::AudioBuffer<float>& buffer,
                                    int startSample,
                                    int numSamples)
{
    if (buffer.getNumChannels() == 0 || numSamples == 0)
        return;

    // Берем левый канал (или моно)
    const float* channelData = buffer.getReadPointer(0, startSample);

    // Обрабатываем блоки размером FFT_SIZE
    int samplesToProcess = std::min(numSamples, FFT_SIZE);
    ProcessFFT(channelData, samplesToProcess);

    update();
}

void SpectrumWidget::ProcessFFT(const float* audioData, int numSamples)
{
    // Копируем данные в FFT буфер
    for (int i = 0; i < FFT_SIZE; ++i)
    {
        if (i < numSamples)
        {
            m_fftData[i] = audioData[i];
        }
        else
        {
            m_fftData[i] = 0.0f;
        }
        m_fftData[FFT_SIZE + i] = 0.0f; // Мнимая часть
    }

    // Применяем оконную функцию
    m_window.multiplyWithWindowingTable(m_fftData.data(), FFT_SIZE);

    // Выполняем FFT
    m_fft.performFrequencyOnlyForwardTransform(m_fftData.data());

    // Обновляем уровни полос
    UpdateBands();
}

void SpectrumWidget::UpdateBands()
{
    // Частотное разрешение: сколько Гц на один бин FFT
    float freqResolution = static_cast<float>(m_sampleRate) / FFT_SIZE;

    // Используем логарифмическое распределение частот
    const float minFreq = 20.0f;    // 20 Гц
    const float maxFreq = 20000.0f; // 20 кГц

    for (int band = 0; band < NUM_BANDS; ++band)
    {
        // Вычисляем диапазон частот для этой полосы (логарифмическая шкала)
        float t0 = static_cast<float>(band) / NUM_BANDS;
        float t1 = static_cast<float>(band + 1) / NUM_BANDS;

        float freqStart = minFreq * std::pow(maxFreq / minFreq, t0);
        float freqEnd = minFreq * std::pow(maxFreq / minFreq, t1);

        // Преобразуем частоты в индексы FFT бинов
        int binStart = static_cast<int>(freqStart / freqResolution);
        int binEnd = static_cast<int>(freqEnd / freqResolution);

        // Ограничиваем диапазон (используем только половину FFT - до Найквиста)
        binStart = qBound(1, binStart, FFT_SIZE / 2 - 1); // Пропускаем DC (0-й бин)
        binEnd = qBound(1, binEnd, FFT_SIZE / 2);

        // Вычисляем среднюю магнитуду в диапазоне
        float sum = 0.0f;
        int count = binEnd - binStart;

        if (count > 0)
        {
            for (int bin = binStart; bin < binEnd; ++bin)
            {
                // JUCE performFrequencyOnlyForwardTransform записывает магнитуды в первую половину массива
                float magnitude = m_fftData[bin];
                sum += magnitude;
            }

            float avgMagnitude = sum / count;

            // -- ИСПРАВЛЕННАЯ НОРМАЛИЗАЦИЯ --
            // Преобразуем в децибелы для перцептивно линейной шкалы
            float db = 20.0f * std::log10(avgMagnitude + 1e-10f);

            // Нормализуем диапазон от -60 дБ до 0 дБ в 0.0-1.0
            float normalized = (db + 60.0f) / 60.0f;
            normalized = qBound(0.0f, normalized, 1.0f);

            // Применяем экспоненциальную кривую для более выразительного отображения
            normalized = std::pow(normalized, 0.7f);

            // Сглаживание с меньшим коэффициентом (более отзывчиво)
            m_bandLevels[band] = m_bandLevels[band] * 0.5f + normalized * 0.5f;

            // Обновление пиков
            if (normalized > m_bandPeaks[band])
            {
                m_bandPeaks[band] = normalized;
                m_bandDecay[band] = 0.0f;
            }
        }
    }
}

float SpectrumWidget::MapFrequencyToBar(int barIndex)
{
    // Логарифмическое распределение частот (20 Гц - 20 кГц)
    float minFreq = 20.0f;
    float maxFreq = 20000.0f;
    float logMin = std::log10(minFreq);
    float logMax = std::log10(maxFreq);

    float t = static_cast<float>(barIndex) / NUM_BANDS;
    return std::pow(10.0f, logMin + t * (logMax - logMin));
}

void SpectrumWidget::Clear()
{
    m_bandLevels.fill(0.0f);
    m_bandPeaks.fill(0.0f);
    m_bandDecay.fill(0.0f);
    update();
}

void SpectrumWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, false);

    painter.fillRect(rect(), m_backgroundColor);

    int w = width();
    int h = height();

    // -- ИСПРАВЛЕННОЕ РИСОВАНИЕ --
    // Ширина столбика и промежутка
    float totalWidth = static_cast<float>(w) / NUM_BANDS;
    float barWidth = totalWidth * 0.8f;  // 80% на столбик
    float spacing = totalWidth * 0.2f;   // 20% на промежуток

    for (int i = 0; i < NUM_BANDS; ++i)
    {
        float level = m_bandLevels[i];
        float peak = m_bandPeaks[i];

        int x = static_cast<int>(i * totalWidth);
        int barHeight = static_cast<int>(level * h * 0.95f);
        int peakY = h - static_cast<int>(peak * h * 0.95f);

        // Рисуем столбик (снизу вверх)
        if (barHeight > 1)
        {
            QRect barRect(x, h - barHeight, static_cast<int>(barWidth), barHeight);
            painter.fillRect(barRect, m_barColor);
        }

        // Рисуем пик (белая горизонтальная линия)
        if (peak > 0.02f)
        {
            painter.setPen(QPen(m_peakColor, 2));
            painter.drawLine(x, peakY, x + static_cast<int>(barWidth), peakY);
        }
    }
}

void SpectrumWidget::timerEvent(QTimerEvent *event)
{
    Q_UNUSED(event);

    // Плавное затухание пиков
    for (int i = 0; i < NUM_BANDS; ++i)
    {
        m_bandDecay[i] += 0.005f; // Скорость падения
        m_bandPeaks[i] -= m_bandDecay[i];

        if (m_bandPeaks[i] < m_bandLevels[i])
        {
            m_bandPeaks[i] = m_bandLevels[i];
        }

        if (m_bandPeaks[i] < 0.0f)
        {
            m_bandPeaks[i] = 0.0f;
        }
    }

    update();
}
