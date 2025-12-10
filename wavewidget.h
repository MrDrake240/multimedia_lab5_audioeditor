#ifndef WAVEWIDGET_H
#define WAVEWIDGET_H

#include <QWidget>
#include <QVector>
#include <QColor>

class WaveWidget : public QWidget
{
    Q_OBJECT

public:
    explicit WaveWidget(QWidget *parent = nullptr);
    ~WaveWidget() override = default;

    // Полная загрузка данных (для отображения оригинального файла при открытии)
    void SetAudioData(const QVector<QVector<float>>& channelsData, int sampleRate);

    // Точечное обновление (перезаписывает кусок графика обработанными данными)
    void UpdateAudioData(qsizetype startSample, const QVector<QVector<float>>& channelsData);

    void SetPlaybackPosition(double position);
    void Clear();

    double GetClickPosition() const { return m_clickPosition; }

signals:
    void PositionClicked(double position);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    // Хранилище данных: [канал][сэмпл]
    QVector<QVector<float>> m_channelsData;

    // Пики для отрисовки: [канал][пиксель]
    QVector<QVector<float>> m_peaksPositive;
    QVector<QVector<float>> m_peaksNegative;

    int m_sampleRate;
    double m_playbackPosition;
    double m_clickPosition;

    QColor m_waveColor;
    QColor m_playedColor;
    QColor m_positionLineColor;
    QColor m_backgroundColor;
    QColor m_channelSeparatorColor;

    // startPixel/endPixel позволяют пересчитывать только узкую полоску графика
    void CalculatePeaks(int startPixel = -1, int endPixel = -1);

    int SampleToPixel(qsizetype sample) const;
};

#endif // WAVEWIDGET_H
