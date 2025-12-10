#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "wavewidget.h"
#include "processedaudiosource.h"
#include <QFileDialog>
#include <QFileInfo>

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
    , m_wasPlayingBeforeSeeking(false)
    , m_noiseGateThreshold(-60.0f)   // Порог -60 дБ
    , m_noiseGateRatio(10.0f)        // Соотношение 10:1
    , m_noiseGateAttack(1.0f)        // Атака 1 мс
    , m_noiseGateRelease(100.0f)     // Затухание 100 мс
{
    ui->setupUi(this);

    m_metaReaderPlayer = new QMediaPlayer(this);
    // Аудиовыход нужен, чтобы Qt 6 не ругался в консоль, но громкость ставим 0
    auto* dummyOutput = new QAudioOutput(this);
    dummyOutput->setVolume(0.0f);
    m_metaReaderPlayer->setAudioOutput(dummyOutput);
    connect(m_metaReaderPlayer, &QMediaPlayer::metaDataChanged, this, &MainWindow::OnMetaDataReady);

    SetupAudio();
    SetupConnections();

    // Инициализация Noise Gate
    m_noiseGateSpec.sampleRate = 44100;
    m_noiseGateSpec.maximumBlockSize = 512;
    m_noiseGateSpec.numChannels = 2;

    m_noiseGate.prepare(m_noiseGateSpec);
    m_noiseGate.setThreshold(m_noiseGateThreshold);
    m_noiseGate.setRatio(m_noiseGateRatio);
    m_noiseGate.setAttack(m_noiseGateAttack);
    m_noiseGate.setRelease(m_noiseGateRelease);

    // Настройка таймера воспроизведения
    m_playbackTimer->setInterval(100);

    // Начальное состояние UI
    ui->m_PlayStopButton->setEnabled(false);
    ui->m_StepPrevButton->setEnabled(false);
    ui->m_stepPlusButton->setEnabled(false);
    ui->m_trackProgressBar->setEnabled(false);
    ui->m_VolumeSlider->setValue(100);

    ShowStatusMessage(tr("Готово. Выберите аудиофайл для воспроизведения."));
}

MainWindow::~MainWindow()
{
    m_transportSource.setSource(nullptr);
    m_sourcePlayer.setSource(nullptr);
    m_processedSource.reset();
    m_deviceManager.removeAudioCallback(&m_sourcePlayer);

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

    // Создаем обработчик звука с эквалайзером
    m_processedSource = std::make_unique<ProcessedAudioSource>(m_transportSource, this);
    m_sourcePlayer.setSource(m_processedSource.get());
    m_deviceManager.addAudioCallback(&m_sourcePlayer);

    // Инициализация спецификации для эквалайзера
    m_audioSpec.sampleRate = 44100;
    m_audioSpec.maximumBlockSize = 512;
    m_audioSpec.numChannels = 2;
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
    connect(ui->m_trackProgressBar, &QSlider::sliderPressed,
            this, &MainWindow::OnTrackSliderPressed);
    connect(ui->m_trackProgressBar, &QSlider::sliderReleased,
            this, &MainWindow::OnTrackSliderReleased);
    connect(ui->m_trackProgressBar, &QSlider::valueChanged,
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
    if(m_isPlaying) ui->m_PlayStopButton->click();
    QString filePath = QFileDialog::getOpenFileName(
        this,
        tr("Выберите аудиофайл"),
        QString(),
        tr("Аудиофайлы (*.mp3 *.flac, *.wav);;Все файлы (*.*)")
        );

    if (!filePath.isEmpty())
    {
        LoadAudioFile(filePath);
    }
}

void MainWindow::LoadAudioFile(const QString& filePath)
{
    // 1. Остановка текущего воспроизведения
    m_transportSource.stop();
    m_transportSource.setSource(nullptr);
    m_readerSource.reset();

    // 2. Открытие файла
    juce::File file(filePath.toStdString());
    auto* reader = m_formatManager.createReaderFor(file);

    if (reader == nullptr)
    {
        ShowStatusMessage(tr("Ошибка: не удалось открыть файл"));
        return;
    }

    // 3. Чтение метаданных (если есть метод)
    // UpdateTrackInfo(reader->metadataValues);
    // Или GetMetaData(filePath) - если вы используете асинхронный метод

    // 4. Настройка источника
    m_readerSource = std::make_unique<juce::AudioFormatReaderSource>(reader, true);
    // Transport source сам сделает ресэмплинг, если частоты не совпадают
    m_transportSource.setSource(m_readerSource.get(), 0, nullptr, reader->sampleRate);

    // Сохраняем параметры ФАЙЛА (для отображения в UI и WaveWidget)
    m_sampleRate = static_cast<int>(reader->sampleRate);
    m_numChannels = static_cast<int>(reader->numChannels);
    m_totalSamples = reader->lengthInSamples;
    m_currentFilePath = filePath;

    // --- ВАЖНОЕ ИСПРАВЛЕНИЕ: Настройка DSP под УСТРОЙСТВО ---

    // Получаем параметры текущего аудиоустройства вывода
    double deviceSampleRate = 44100.0;
    int deviceChannels = 2; // По умолчанию стерео

    auto* currentDevice = m_deviceManager.getCurrentAudioDevice();
    if (currentDevice)
    {
        deviceSampleRate = currentDevice->getCurrentSampleRate();
        // Нам важны output каналы, так как обработка идет перед выводом
        auto activeChans = currentDevice->getActiveOutputChannels();
        if (activeChans.countNumberOfSetBits() > 0) {
            // Обычно 2, но берем реальность.
            // Но для простоты обработки лучше всегда готовить DSP как минимум на 2 канала
            deviceChannels = std::max(2, activeChans.countNumberOfSetBits());
        }
    }

    // Настраиваем спецификации DSP под УСТРОЙСТВО
    m_noiseGateSpec.sampleRate = deviceSampleRate;
    m_noiseGateSpec.numChannels = deviceChannels;
    m_noiseGateSpec.maximumBlockSize = 512; // Стандартный блок

    m_audioSpec.sampleRate = deviceSampleRate;
    m_audioSpec.numChannels = deviceChannels;
    m_audioSpec.maximumBlockSize = 512;

    // Применяем настройки к процессорам
    m_noiseGate.prepare(m_noiseGateSpec);

    for (auto& filter : m_equalizerFilters)
    {
        filter.prepare(m_audioSpec);
    }

    // Принудительно обновляем коэффициенты эквалайзера под новую частоту устройства
    OnEqualizerChanged();

    // --------------------------------------------------------

    // 5. Загрузка буфера для визуализации (WaveWidget рисует исходный файл)
    m_audioBuffer.setSize(m_numChannels, static_cast<int>(m_totalSamples));
    // Читаем весь файл в память (осторожно с большими файлами > 500мб)
    reader->read(&m_audioBuffer, 0, static_cast<int>(m_totalSamples), 0, true, true);

    // 6. Обновление UI
    ui->m_filePathLabel->setText(QFileInfo(filePath).fileName()); // Имя файла пока метаданные грузятся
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

    UpdateWaveWidget();

    // Статус
    ShowStatusMessage(tr("Файл загружен: %1 (%2 Hz)").arg(QFileInfo(filePath).fileName()).arg(m_sampleRate));

    GetMetaData(filePath);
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
    if (ui->m_trackProgressBar->isSliderDown())
    {
        m_transportSource.setPosition(static_cast<double>(value));
        UpdateTimeLabels();
    }
}

void MainWindow::OnVolumeChanged(int value)
{
    m_volume = static_cast<float>(value) / 100.0f;
    m_transportSource.setGain(m_volume);

    ShowStatusMessage(tr("Громкость: %1%").arg(value), 1000);
}

void MainWindow::OnEqualizerChanged()
{
    QMutexLocker locker(&m_equalizerMutex);

    // Получаем настройки эквалайзера
    QVector<int> bandValues = ui->m_EqualizerWidget->GetBandValues();

    // Частоты для каждой полосы (в Гц)
    const std::array<float, NUM_EQ_BANDS> frequencies = {
        32.0f, 64.0f, 125.0f, 250.0f, 500.0f,
        1000.0f, 2000.0f, 4000.0f, 8000.0f, 16000.0f
    };

    // Инициализация фильтров при первом использовании
    static bool filtersInitialized = false;
    if (!filtersInitialized)
    {
        for (auto& filter : m_equalizerFilters)
        {
            filter.prepare(m_audioSpec);
        }
        filtersInitialized = true;
    }

    // Настройка каждого фильтра
    for (int i = 0; i < NUM_EQ_BANDS; ++i)
    {
        float gainDB = static_cast<float>(bandValues[i]);
        float gainLinear = juce::Decibels::decibelsToGain(gainDB);

        auto coefficients = juce::dsp::IIR::Coefficients<float>::makePeakFilter(
            m_sampleRate,
            frequencies[i],
            1.0f,
            gainLinear
            );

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

    QQueue<AudioBlockChunk> chunks;
    {
        QMutexLocker locker(&m_visualMutex);
        if (!m_visualQueue.isEmpty()) {
            chunks = m_visualQueue;
            m_visualQueue.clear();
        }
    }

    auto* waveWidget = qobject_cast<WaveWidget*>(ui->m_WaveWidget);
    if (waveWidget && !chunks.isEmpty()) {
        for (const auto& chunk : chunks) {
            waveWidget->UpdateAudioData(chunk.startSample, chunk.data);
        }
    }

    UpdateTimeLabels();
}

void MainWindow::OnTrackSliderPressed()
{
    m_wasPlayingBeforeSeeking = m_isPlaying;

    if (m_isPlaying)
    {
        m_transportSource.stop();
        m_playbackTimer->stop();
    }
}

void MainWindow::OnTrackSliderReleased()
{
    int value = ui->m_trackProgressBar->value();
    m_transportSource.setPosition(static_cast<double>(value));
    UpdateTimeLabels();

    if (m_wasPlayingBeforeSeeking)
    {
        m_transportSource.start();
        m_playbackTimer->start();
    }

    m_wasPlayingBeforeSeeking = false;
}

void MainWindow::OnMetaDataReady()
{
    QMediaMetaData metaData = m_metaReaderPlayer->metaData();

    QString title = metaData.stringValue(QMediaMetaData::Title);
    if (title.isEmpty()) {
        title = QFileInfo(m_metaReaderPlayer->source().toLocalFile()).fileName();
    }

    QString artist = metaData.stringValue(QMediaMetaData::ContributingArtist);
    if (artist.isEmpty()) {
        artist = metaData.stringValue(QMediaMetaData::AlbumArtist);
    }
    if (artist.isEmpty()) artist = "Unknown Artist";

    QString album = metaData.stringValue(QMediaMetaData::AlbumTitle);

    QString year = metaData.stringValue(QMediaMetaData::Date); // Часто возвращает полный ISO формат

    ui->m_AudioTitle->setText(title);
    ui->m_AudioArtist->setText(artist);
    ui->m_AudioAlbum->setText(album);
    ui->m_AudioYear->setText(year);

    setWindowTitle(QString("%1 - %2").arg(artist, title));

    QImage coverImage = metaData.value(QMediaMetaData::CoverArtImage).value<QImage>();

    if (coverImage.isNull()) {
        coverImage = metaData.value(QMediaMetaData::ThumbnailImage).value<QImage>();
    }

    if (!coverImage.isNull()) {
        QPixmap coverPixmap = QPixmap::fromImage(coverImage);

        int w = ui->m_AudioCover->width();
        int h = ui->m_AudioCover->height();
        ui->m_AudioCover->setPixmap(coverPixmap.scaled(w, h, Qt::KeepAspectRatio, Qt::SmoothTransformation));

        qDebug() << "Cover art loaded:" << coverImage.size();
    } else {
        ui->m_AudioCover->setPixmap(QPixmap());
        qDebug() << "No cover art found.";
    }
}

void MainWindow::GetMetaData(const QString &filePath)
{
    ui->m_AudioTitle->setText("Loading...");
    ui->m_AudioArtist->setText("");
    ui->m_AudioAlbum->setText("");
    ui->m_AudioYear->setText("");
    ui->m_AudioCover->setPixmap(QPixmap());

    m_metaReaderPlayer->setSource(QUrl::fromLocalFile(filePath));
}

void MainWindow::UpdateTimeLabels()
{
    double currentPos = m_transportSource.getCurrentPosition();
    ui->m_CurrentTimeValue->setText(FormatTime(currentPos));

    if (!ui->m_trackProgressBar->isSliderDown())
    {
        //ui->m_trackProgressBar->setValue(static_cast<int>(currentPos));
        ui->m_trackProgressBar->blockSignals(true);
        ui->m_trackProgressBar->setValue(static_cast<int>(currentPos));
        ui->m_trackProgressBar->blockSignals(false);
    }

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
    if (!waveWidget || m_audioBuffer.getNumSamples() == 0) return;

    int numSamples = m_audioBuffer.getNumSamples();
    QVector<QVector<float>> fullData(m_numChannels);

    for (int ch = 0; ch < m_numChannels; ++ch) {
        fullData[ch].resize(numSamples);
        std::memcpy(fullData[ch].data(), m_audioBuffer.getReadPointer(ch), numSamples * sizeof(float));
    }

    waveWidget->SetAudioData(fullData, m_sampleRate);
}

void MainWindow::AddProcessedBlockToVisualizer(qsizetype startSample, const juce::AudioBuffer<float> &buffer)
{
    if (m_totalSamples == 0) return;

    AudioBlockChunk chunk;
    chunk.startSample = startSample;

    int bufferChannels = buffer.getNumChannels();
    int numSamples = buffer.getNumSamples();

    chunk.data.resize(bufferChannels);
    for (int ch = 0; ch < bufferChannels; ++ch) {
        chunk.data[ch].resize(numSamples);
        if (numSamples > 0) {
            std::memcpy(chunk.data[ch].data(), buffer.getReadPointer(ch), numSamples * sizeof(float));
        }
    }

    QMutexLocker locker(&m_visualMutex);
    m_visualQueue.enqueue(chunk);
}

void MainWindow::ShowStatusMessage(const QString& message, int timeout)
{
    ui->statusbar->showMessage(message, timeout);
}

void MainWindow::ApplyEqualizerToBlock(juce::AudioBuffer<float>& buffer,
                                       int startSample,
                                       int numSamples)
{
    QMutexLocker locker(&m_equalizerMutex);

    if (numSamples == 0)
        return;

    juce::AudioBuffer<float> subBuffer(
        buffer.getArrayOfWritePointers(),
        buffer.getNumChannels(),
        startSample,
        numSamples
        );

    juce::dsp::AudioBlock<float> block(subBuffer);

    for (auto& filter : m_equalizerFilters)
    {
        juce::dsp::ProcessContextReplacing<float> context(block);
        filter.process(context);
    }
}

void MainWindow::ApplyNoiseReductionToBlock(juce::AudioBuffer<float> &buffer, int startSample, int numSamples)
{
    QMutexLocker locker(&m_noiseMutex);

    if (numSamples == 0)
        return;

    juce::AudioBuffer<float> subBuffer(
        buffer.getArrayOfWritePointers(),
        buffer.getNumChannels(),
        startSample,
        numSamples
        );

    juce::dsp::AudioBlock<float> block(subBuffer);
    juce::dsp::ProcessContextReplacing<float> context(block);

    m_noiseGate.process(context);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
}
