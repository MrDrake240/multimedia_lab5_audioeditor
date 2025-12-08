#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "wavewidget.h"
#include <QFileDialog>
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_sampleRate(44100)
    , m_numChannels(2)
    , m_totalSamples(0)
    , m_noiseReductionEnabled(false)
    , m_playbackTimer(new QTimer(this))
    , m_volume(1.0f)
    , m_isPlaying(false)
{
    ui->setupUi(this);

    SetupAudio();
    SetupConnections();

    // Инициализация RNNoise
    //m_denoiseState = rnnoise_create(nullptr);

    // Настройка таймера воспроизведения
    m_playbackTimer->setInterval(100);

    // Начальное состояние UI
    ui->m_PlayStopButton->setEnabled(false);
    ui->m_StepPrevButton->setEnabled(false);
    ui->m_stepPlusButton->setEnabled(false);
    ui->m_trackProgressBar->setEnabled(false);
    ui->m_VolumeSlider->setValue(80);

    ShowStatusMessage(tr("Готово. Выберите аудиофайл для воспроизведения."));
}

MainWindow::~MainWindow()
{
    m_transportSource.setSource(nullptr);
    m_deviceManager.removeAudioCallback(&m_sourcePlayer);

    // if (m_denoiseState)
    //     rnnoise_destroy(m_denoiseState);

    delete ui;
}

void MainWindow::SetupAudio()
{
    // Регистрация форматов аудио
    m_formatManager.registerBasicFormats();

    // Инициализация аудиоустройства
    juce::String error = m_deviceManager.initialiseWithDefaultDevices(0, 2);
    if (error.isNotEmpty())
    {
        ShowStatusMessage(tr("Ошибка инициализации аудио: %1").arg(QString::fromStdString(error.toStdString())));
        return;
    }

    m_sourcePlayer.setSource(&m_transportSource);
    m_deviceManager.addAudioCallback(&m_sourcePlayer);
}

void MainWindow::SetupConnections()
{
    connect(ui->m_fileSelectButton, &QPushButton::clicked,
            this, &MainWindow::OnFileSelectClicked);
    connect(ui->m_PlayStopButton, &QPushButton::toggled,
            this, &MainWindow::OnPlayStopToggled);
    connect(ui->m_StepPrevButton, &QPushButton::clicked,
            this, &MainWindow::OnStepPrevClicked);
    connect(ui->m_stepPlusButton, &QPushButton::clicked,
            this, &MainWindow::OnStepPlusClicked);
    connect(ui->m_trackProgressBar, &QSlider::sliderMoved,
            this, &MainWindow::OnTrackProgressChanged);
    connect(ui->m_VolumeSlider, &QSlider::valueChanged,
            this, &MainWindow::OnVolumeChanged);
    connect(ui->m_EqualizerWidget, &EqualizerWidget::Changed,
            this, &MainWindow::OnEqualizerChanged);
    connect(ui->m_NoiseReductionCheckBox, &QCheckBox::toggled,
            this, &MainWindow::OnNoiseReductionToggled);
    connect(m_playbackTimer, &QTimer::timeout,
            this, &MainWindow::OnPlaybackTimerTick);
}

void MainWindow::OnFileSelectClicked()
{
    QString filePath = QFileDialog::getOpenFileName(
        this,
        tr("Выберите аудиофайл"),
        QString(),
        tr("Аудиофайлы (*.wav *.mp3 *.flac *.ogg *.aiff);;Все файлы (*.*)")
        );

    if (!filePath.isEmpty())
    {
        LoadAudioFile(filePath);
    }
}

void MainWindow::LoadAudioFile(const QString& filePath)
{
    // Остановка текущего воспроизведения
    m_transportSource.stop();
    m_transportSource.setSource(nullptr);
    m_readerSource.reset();

    juce::File file(filePath.toStdString());
    auto* reader = m_formatManager.createReaderFor(file);

    if (reader == nullptr)
    {
        ShowStatusMessage(tr("Ошибка: не удалось открыть файл"));
        return;
    }

    m_readerSource = std::make_unique<juce::AudioFormatReaderSource>(reader, true);
    m_transportSource.setSource(m_readerSource.get(), 0, nullptr, reader->sampleRate);

    m_sampleRate = static_cast<int>(reader->sampleRate);
    m_numChannels = static_cast<int>(reader->numChannels);
    m_totalSamples = reader->lengthInSamples;
    m_currentFilePath = filePath;

    // Загрузка буфера для визуализации
    m_audioBuffer.setSize(m_numChannels, static_cast<int>(m_totalSamples));
    reader->read(&m_audioBuffer, 0, static_cast<int>(m_totalSamples), 0, true, true);

    // Обновление UI
    ui->m_filePathLabel->setText(filePath);
    ui->m_trackProgressBar->setRange(0, static_cast<int>(m_totalSamples / m_sampleRate));
    ui->m_trackProgressBar->setValue(0);

    double duration = static_cast<double>(m_totalSamples) / m_sampleRate;
    ui->m_MaxTimeValue->setText(FormatTime(duration));
    ui->m_CurrentTimeValue->setText(FormatTime(0));

    // Активация элементов управления
    ui->m_PlayStopButton->setEnabled(true);
    ui->m_StepPrevButton->setEnabled(true);
    ui->m_stepPlusButton->setEnabled(true);
    ui->m_trackProgressBar->setEnabled(true);

    // Обновление виджета волны
    UpdateWaveWidget();

    // Применение текущих настроек
    OnVolumeChanged(ui->m_VolumeSlider->value());

    ShowStatusMessage(tr("Файл загружен: %1").arg(QFileInfo(filePath).fileName()));
}

void MainWindow::OnPlayStopToggled(bool checked)
{
    m_isPlaying = checked;

    if (checked)
    {
        m_transportSource.start();
        m_playbackTimer->start();
        ui->m_PlayStopButton->setText(tr("Пауза"));
    }
    else
    {
        m_transportSource.stop();
        m_playbackTimer->stop();
        ui->m_PlayStopButton->setText(tr("Воспр."));
    }
}

void MainWindow::OnStepPrevClicked()
{
    double currentPos = m_transportSource.getCurrentPosition();
    double newPos = std::max(0.0, currentPos - 10.0);
    m_transportSource.setPosition(newPos);
    UpdateTimeLabels();
}

void MainWindow::OnStepPlusClicked()
{
    double currentPos = m_transportSource.getCurrentPosition();
    double duration = m_transportSource.getLengthInSeconds();
    double newPos = std::min(duration, currentPos + 10.0);
    m_transportSource.setPosition(newPos);
    UpdateTimeLabels();
}

void MainWindow::OnTrackProgressChanged(int value)
{
    m_transportSource.setPosition(static_cast<double>(value));
    UpdateTimeLabels();
}

void MainWindow::OnVolumeChanged(int value)
{
    m_volume = static_cast<float>(value) / 100.0f;
    m_transportSource.setGain(m_volume);
    ShowStatusMessage(tr("Громкость: %1%").arg(value), 1000);
}

void MainWindow::OnEqualizerChanged()
{
    QVector<int> bandValues = ui->m_EqualizerWidget->GetBandValues();
    m_equalizerEnabled = ui->m_EqualizerWidget->GetisActive();

    if (!m_equalizerEnabled)
    {
        ShowStatusMessage(tr("Эквалайзер выключен"), 1000);
        return;
    }

    // Частоты для каждой полосы (в Гц)
    const std::array<float, NUM_EQ_BANDS> frequencies = {
        32.0f, 64.0f, 125.0f, 250.0f, 500.0f,
        1000.0f, 2000.0f, 4000.0f, 8000.0f, 16000.0f
    };

    // Подготовка спецификации (если еще не готова)
    if (m_audioSpec.sampleRate == 0)
    {
        m_audioSpec.sampleRate = m_sampleRate;
        m_audioSpec.maximumBlockSize = 512;
        m_audioSpec.numChannels = m_numChannels;

        // Инициализация всех фильтров
        for (auto& filter : m_equalizerFilters)
        {
            filter.prepare(m_audioSpec);
        }
    }

    // Настройка каждого фильтра (теперь в обычном цикле)
    for (int i = 0; i < NUM_EQ_BANDS; ++i)
    {
        float gainDB = static_cast<float>(bandValues[i]);  // Значение в дБ (-12 до +12)
        float gainLinear = juce::Decibels::decibelsToGain(gainDB);

        // Создаем коэффициенты пик-фильтра
        auto coefficients = juce::dsp::IIR::Coefficients<float>::makePeakFilter(
            m_sampleRate,
            frequencies[i],  // Центральная частота
            1.0f,            // Q-фактор (ширина полосы)
            gainLinear       // Усиление
            );

        // Применяем коэффициенты к фильтру
        m_equalizerFilters[i].coefficients = coefficients;
    }

    ShowStatusMessage(tr("Эквалайзер обновлен"), 1000);
}

void MainWindow::OnNoiseReductionToggled(bool checked)
{
    m_noiseReductionEnabled = checked;
    QString state = checked ? tr("включено") : tr("выключено");
    ShowStatusMessage(tr("Шумоподавление %1").arg(state), 1500);
}

void MainWindow::OnPlaybackTimerTick()
{
    if (!m_transportSource.isPlaying())
    {
        // Трек закончился
        if (m_transportSource.getCurrentPosition() >= m_transportSource.getLengthInSeconds() - 0.1)
        {
            ui->m_PlayStopButton->setChecked(false);
            m_transportSource.setPosition(0);
        }
    }
    UpdateTimeLabels();
}

void MainWindow::UpdateTimeLabels()
{
    double currentPos = m_transportSource.getCurrentPosition();
    ui->m_CurrentTimeValue->setText(FormatTime(currentPos));

    if (!ui->m_trackProgressBar->isSliderDown())
    {
        ui->m_trackProgressBar->setValue(static_cast<int>(currentPos));
    }

    // Обновление позиции на WaveWidget
    auto* waveWidget = qobject_cast<WaveWidget*>(ui->m_WaveWidget);
    if (waveWidget)
    {
        double progress = currentPos / m_transportSource.getLengthInSeconds();
        waveWidget->SetPlaybackPosition(progress);
    }
}

QString MainWindow::FormatTime(double seconds)
{
    int mins = static_cast<int>(seconds) / 60;
    int secs = static_cast<int>(seconds) % 60;
    return QString("%1:%2").arg(mins, 2, 10, QChar('0')).arg(secs, 2, 10, QChar('0'));
}

void MainWindow::UpdateWaveWidget()
{
    auto* waveWidget = qobject_cast<WaveWidget*>(ui->m_WaveWidget);
    if (waveWidget && m_audioBuffer.getNumSamples() > 0)
    {
        // Передаем данные левого канала (или моно)
        QVector<float> samples;
        samples.reserve(m_audioBuffer.getNumSamples());
        const float* channelData = m_audioBuffer.getReadPointer(0);
        for (int i = 0; i < m_audioBuffer.getNumSamples(); ++i)
        {
            samples.append(channelData[i]);
        }
        waveWidget->SetAudioData(samples, m_sampleRate);
    }
}

void MainWindow::ShowStatusMessage(const QString& message, int timeout)
{
    ui->statusbar->showMessage(message, timeout);
}
