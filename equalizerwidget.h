#ifndef EQUALIZERWIDGET_H
#define EQUALIZERWIDGET_H

#include <QSlider>
#include <QWidget>

namespace Ui {
class EqualizerWidget;
}

class EqualizerWidget : public QWidget
{
    Q_OBJECT

public:
    explicit EqualizerWidget(QWidget *parent = nullptr);
    ~EqualizerWidget();

    QVector<int> GetBandValues() const;
    void SetBandValues(const QVector<int>& values);
    bool GetisActive() const;
    void SetisActive(bool isActive);


private slots:
    void OnPresetChanged(int index);
    void EmitChanged();

private:
    Ui::EqualizerWidget *ui;

    QVector<QSlider*> m_BandSliders;
    void ApplyPreset(const QString& preset);
    void SetupConnections();

signals:
    void Changed();
};

#endif // EQUALIZERWIDGET_H
