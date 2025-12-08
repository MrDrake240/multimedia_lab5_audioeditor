#ifndef WAVEWIDGET_H
#define WAVEWIDGET_H

#include <QWidget>
#include <QVector>
#include <QPainter>
#include <QMouseEvent>

class WaveWidget : public QWidget
{
    Q_OBJECT

public:
    explicit WaveWidget(QWidget *parent = nullptr);
    ~WaveWidget() = default;

    void SetAudioData(const QVector<float>& samples, int sampleRate);
    void SetPlaybackPosition(double position); // 0.0 - 1.0
    void Clear();

    double GetClickPosition() const { return m_clickPosition; }

signals:
    void PositionClicked(double position); // 0.0 - 1.0

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    QVector<float> m_samples;
    QVector<float> m_peaksPositive;  // Предвычисленные пики для отрисовки
    QVector<float> m_peaksNegative;
    int m_sampleRate;
    double m_playbackPosition;       // 0.0 - 1.0
    double m_clickPosition;

    QColor m_waveColor;
    QColor m_playedColor;
    QColor m_positionLineColor;
    QColor m_backgroundColor;

    void CalculatePeaks();
};

#endif // WAVEWIDGET_H
