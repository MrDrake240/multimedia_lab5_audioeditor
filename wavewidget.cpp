#include "wavewidget.h"
#include <QPainter>
#include <QPaintEvent>
#include <QMouseEvent>
#include <QtMath>
#include <algorithm>

WaveWidget::WaveWidget(QWidget *parent)
    : QWidget(parent)
    , m_sampleRate(44100)
    , m_playbackPosition(0.0)
    , m_clickPosition(0.0)
    , m_waveColor(QColor(70, 130, 180))
    , m_playedColor(QColor(100, 180, 220))
    , m_positionLineColor(QColor(255, 100, 100))
    , m_backgroundColor(QColor(30, 30, 30))
    , m_channelSeparatorColor(QColor(60, 60, 60))
{
    setMouseTracking(true);
}

void WaveWidget::SetAudioData(const QVector<QVector<float>>& channelsData, int sampleRate)
{
    m_channelsData = channelsData;
    m_sampleRate = sampleRate;
    m_playbackPosition = 0.0;

    CalculatePeaks();
    update();
}

void WaveWidget::UpdateAudioData(qsizetype startSample, const QVector<QVector<float>>& newChannelsData)
{
    // if (m_channelsData.isEmpty() || newChannelsData.isEmpty()) return;
    // if (m_channelsData.size() != newChannelsData.size()) return;

    // qsizetype totalSamples = m_channelsData[0].size();
    if (m_channelsData.isEmpty() || newChannelsData.isEmpty()) return;

    int channelsToProcess = qMin(m_channelsData.size(), newChannelsData.size());

    qsizetype totalSamples = m_channelsData[0].size();

    for (int ch = 0; ch < channelsToProcess; ++ch) {
        qsizetype count = qMin(newChannelsData[ch].size(), totalSamples - startSample);
        if (count > 0) {
            std::copy(newChannelsData[ch].begin(),
                      newChannelsData[ch].begin() + count,
                      m_channelsData[ch].begin() + startSample);
        }
    }

    for (int ch = 0; ch < m_channelsData.size(); ++ch) {
        qsizetype count = qMin(newChannelsData[ch].size(), totalSamples - startSample);
        if (count > 0) {
            std::copy(newChannelsData[ch].begin(),
                      newChannelsData[ch].begin() + count,
                      m_channelsData[ch].begin() + startSample);
        }
    }

    if (width() > 0) {
        int startPixel = SampleToPixel(startSample);
        int endPixel = SampleToPixel(startSample + newChannelsData[0].size()) + 2;
        CalculatePeaks(startPixel, endPixel);
    }
    update();
}

void WaveWidget::CalculatePeaks(int startPixel, int endPixel)
{
    if (m_channelsData.isEmpty()) {
        m_peaksPositive.clear();
        m_peaksNegative.clear();
        return;
    }
    if (width() <= 0) return;

    int numChannels = m_channelsData.size();
    int w = width();

    bool needsResize = (m_peaksPositive.size() != numChannels);
    if (!needsResize) {
        for (int i = 0; i < numChannels; ++i) {
            if (m_peaksPositive[i].size() != w) {
                needsResize = true;
                break;
            }
        }
    }

    if (needsResize) {
        startPixel = 0;
        endPixel = w;

        m_peaksPositive.resize(numChannels);
        m_peaksNegative.resize(numChannels);
        for(int i=0; i<numChannels; ++i) {
            m_peaksPositive[i].fill(0.0f, w);
            m_peaksNegative[i].fill(0.0f, w);
        }
    }
    else {
        if (startPixel < 0) startPixel = 0;
        if (endPixel < 0 || endPixel > w) endPixel = w;
    }

    qsizetype totalSamples = m_channelsData[0].size();
    int samplesPerPixel = totalSamples / w;
    if (samplesPerPixel < 1) samplesPerPixel = 1;

    for (int ch = 0; ch < numChannels; ++ch) {
        if (m_peaksPositive[ch].size() < w) continue;

        const auto& data = m_channelsData[ch];

        for (int x = startPixel; x < endPixel; ++x) {
            qsizetype idxStart = static_cast<qsizetype>(x) * samplesPerPixel;
            qsizetype idxEnd = qMin(idxStart + samplesPerPixel, totalSamples);

            float maxVal = 0.0f;
            float minVal = 0.0f;

            if (idxEnd > idxStart) {
                for (qsizetype i = idxStart; i < idxEnd; ++i) {
                    float val = data[i];
                    if (val > maxVal) maxVal = val;
                    if (val < minVal) minVal = val;
                }
            }
            if (x < m_peaksPositive[ch].size()) {
                m_peaksPositive[ch][x] = maxVal;
                m_peaksNegative[ch][x] = minVal;
            }
        }
    }
}

int WaveWidget::SampleToPixel(qsizetype sample) const
{
    if (m_channelsData.isEmpty() || m_channelsData[0].isEmpty() || width() == 0) return 0;
    return static_cast<int>((double(sample) / m_channelsData[0].size()) * width());
}

void WaveWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    painter.fillRect(rect(), m_backgroundColor); // Фон

    if (m_channelsData.isEmpty()) return;

    int w = width();
    int h = height();
    int numChannels = m_channelsData.size();
    int channelHeight = h / numChannels;
    int positionX = static_cast<int>(m_playbackPosition * w);

    for (int ch = 0; ch < numChannels; ++ch) {
        int topY = ch * channelHeight;
        int centerY = topY + channelHeight / 2;
        float scaleY = (channelHeight / 2.0f) * 0.9f;

        if (ch > 0) {
            painter.setPen(m_channelSeparatorColor);
            painter.drawLine(0, topY, w, topY);
        }

        painter.setPen(QColor(80, 80, 80));
        painter.drawLine(0, centerY, w, centerY);

        const auto& pPos = m_peaksPositive[ch];
        const auto& pNeg = m_peaksNegative[ch];

        for (int x = 0; x < w && x < pPos.size(); ++x) {
            QColor color = (x < positionX) ? m_playedColor : m_waveColor;
            painter.setPen(color);

            int y1 = centerY - static_cast<int>(pPos[x] * scaleY);
            int y2 = centerY - static_cast<int>(pNeg[x] * scaleY);

            y1 = qBound(topY, y1, topY + channelHeight - 1);
            y2 = qBound(topY, y2, topY + channelHeight - 1);

            painter.drawLine(x, y1, x, y2);
        }
    }

    if (m_playbackPosition > 0.0) {
        painter.setPen(QPen(m_positionLineColor, 2));
        painter.drawLine(positionX, 0, positionX, h);
    }
    painter.setPen(QPen(QColor(60, 60, 60), 1));
    painter.drawRect(0, 0, w - 1, h - 1);
}

void WaveWidget::SetPlaybackPosition(double position) {
    if (qAbs(m_playbackPosition - position) > 0.001) {
        m_playbackPosition = qBound(0.0, position, 1.0);
        update();
    }
}
void WaveWidget::Clear() {
    m_channelsData.clear();
    m_peaksPositive.clear();
    m_peaksNegative.clear();
    update();
}
void WaveWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton && !m_channelsData.isEmpty()) {
        m_clickPosition = static_cast<double>(event->pos().x()) / width();
        emit PositionClicked(qBound(0.0, m_clickPosition, 1.0));
    }
    QWidget::mousePressEvent(event);
}
void WaveWidget::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    CalculatePeaks();
}
