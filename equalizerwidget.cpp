#include "equalizerwidget.h"
#include "ui_equalizerwidget.h"

EqualizerWidget::EqualizerWidget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::EqualizerWidget)
{
    ui->setupUi(this);

    m_BandSliders = {
        ui->m_BandSlider_32,
        ui->m_BandSlider_64,
        ui->m_BandSlider_125,
        ui->m_BandSlider_250,
        ui->m_BandSlider_500,
        ui->m_BandSlider_1k,
        ui->m_BandSlider_2k,
        ui->m_BandSlider_4k,
        ui->m_BandSlider_8k,
        ui->m_BandSlider_16k
    };

    SetupConnections();
}

EqualizerWidget::~EqualizerWidget()
{
    delete ui;
}

void EqualizerWidget::SetupConnections()
{
    connect(ui->m_PresetComboBox, &QComboBox::currentIndexChanged, this, &EqualizerWidget::OnPresetChanged);

    // Для всех слайдеров
    for (auto* slider : m_BandSliders)
        connect(slider, &QSlider::valueChanged, this, &EqualizerWidget::EmitChanged);
}

void EqualizerWidget::OnPresetChanged(int index)
{
    QString preset = ui->m_PresetComboBox->itemText(index);
    ApplyPreset(preset);
    EmitChanged();
}

void EqualizerWidget::ApplyPreset(const QString& preset)
{
    QMap<QString, QVector<int>> presets {
        { "Default",  QVector<int>{0,0,0,0,0,0,0,0,0,0} },
        { "Rock",      QVector<int>{5,3,0,-2,-2,2,5,6,4,2} },
        { "Pop",       QVector<int>{2,3,4,1,0,1,2,3,4,1} },
        { "Classical", QVector<int>{-3,-2,0,2,4,4,2,0,-2,-3} },
        { "Jazz",      QVector<int>{2,3,2,0,0,1,2,3,2,1} }
    };

    if (presets.contains(preset))
        SetBandValues(presets[preset]);
}

void EqualizerWidget::SetBandValues(const QVector<int>& values)
{
    for (int i = 0; i < m_BandSliders.size() && i < values.size(); ++i)
        m_BandSliders[i]->setValue(values[i]);
}

bool EqualizerWidget::GetisActive() const
{
    return ui->m_EqualizerGroupBox->isChecked();
}

void EqualizerWidget::SetisActive(bool isActive)
{
    ui->m_EqualizerGroupBox->setChecked(isActive);
}

void EqualizerWidget::EmitChanged()
{
    emit Changed();
}

QVector<int> EqualizerWidget::GetBandValues() const
{
    QVector<int> values;
    for (const auto* slider : m_BandSliders)
        values.append(slider->value());
    return values;
}

