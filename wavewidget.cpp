#include "wavewidget.h"
#include <algorithm>
#include <cmath>

WaveWidget::WaveWidget(QWidget *parent)
    : QWidget(parent)
    , m_sampleRate(44100)
    , m_playbackPosition(0.0)
    , m_clickPosition(0.0)
    , m_waveColor(QColor(70, 130, 180))      // Steel Blue
    , m_playedColor(QColor(100, 180, 220))   // Светлее для проигранной части
    , m_positionLineColor(QColor(255, 100, 100)) // Красная линия позиции
    , m_backgroundColor(QColor(30, 30, 30))  // Темный фон
{
    setMinimumHeight(80);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMouseTracking(true);
}

void WaveWidget::SetAudioData(const QVector<float>& samples, int sampleRate)
{
    m_samples = samples;
    m_sampleRate = sampleRate;
    m_playbackPosition = 0.0;
    CalculatePeaks();
    update();
}

void WaveWidget::SetPlaybackPosition(double position)
{
    if (qAbs(m_playbackPosition - position) > 0.001)
    {
        m_playbackPosition = qBound(0.0, position, 1.0);
        update();
    }
}

void WaveWidget::Clear()
{
    m_samples.clear();
    m_peaksPositive.clear();
    m_peaksNegative.clear();
    m_playbackPosition = 0.0;
    update();
}

void WaveWidget::CalculatePeaks()
{
    m_peaksPositive.clear();
    m_peaksNegative.clear();

    if (m_samples.isEmpty() || width() <= 0)
        return;

    int pixelCount = width();
    int samplesPerPixel = m_samples.size() / pixelCount;

    if (samplesPerPixel < 1)
        samplesPerPixel = 1;

    m_peaksPositive.reserve(pixelCount);
    m_peaksNegative.reserve(pixelCount);

    for (int pixel = 0; pixel < pixelCount; ++pixel)
    {
        int startSample = pixel * samplesPerPixel;
        int endSample = qMin(startSample + samplesPerPixel, static_cast<int>(m_samples.size()));

        float maxVal = 0.0f;
        float minVal = 0.0f;

        for (int i = startSample; i < endSample; ++i)
        {
            float sample = m_samples[i];
            if (sample > maxVal) maxVal = sample;
            if (sample < minVal) minVal = sample;
        }

        m_peaksPositive.append(maxVal);
        m_peaksNegative.append(minVal);
    }
}

void WaveWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // Фон
    painter.fillRect(rect(), m_backgroundColor);

    if (m_peaksPositive.isEmpty())
    {
        // Нет данных - рисуем подсказку
        painter.setPen(QColor(100, 100, 100));
        painter.drawText(rect(), Qt::AlignCenter, tr("Загрузите аудиофайл"));
        return;
    }

    int w = width();
    int h = height();
    int centerY = h / 2;
    float scaleY = static_cast<float>(h) / 2.0f * 0.9f; // 90% высоты

    int positionX = static_cast<int>(m_playbackPosition * w);

    // Рисуем волну
    for (int x = 0; x < m_peaksPositive.size() && x < w; ++x)
    {
        QColor color = (x < positionX) ? m_playedColor : m_waveColor;
        painter.setPen(color);

        int y1 = centerY - static_cast<int>(m_peaksPositive[x] * scaleY);
        int y2 = centerY - static_cast<int>(m_peaksNegative[x] * scaleY);

        // Ограничение в пределах виджета
        y1 = qBound(0, y1, h);
        y2 = qBound(0, y2, h);

        painter.drawLine(x, y1, x, y2);
    }

    // Центральная линия
    painter.setPen(QPen(QColor(80, 80, 80), 1));
    painter.drawLine(0, centerY, w, centerY);

    // Линия текущей позиции
    if (m_playbackPosition > 0.0)
    {
        painter.setPen(QPen(m_positionLineColor, 2));
        painter.drawLine(positionX, 0, positionX, h);
    }

    // Рамка
    painter.setPen(QPen(QColor(60, 60, 60), 1));
    painter.drawRect(0, 0, w - 1, h - 1);
}

void WaveWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && !m_samples.isEmpty())
    {
        m_clickPosition = static_cast<double>(event->pos().x()) / width();
        m_clickPosition = qBound(0.0, m_clickPosition, 1.0);
        emit PositionClicked(m_clickPosition);
    }
    QWidget::mousePressEvent(event);
}

void WaveWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    CalculatePeaks(); // Пересчитываем пики при изменении размера
}
