#include "MainWindow.h"
#include <QMessageBox>
#include <QTime>
#include <QTimer>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , videoControl(nullptr)
    , filterManager(nullptr)
{
    // 创建视频控制器
    videoControl = new VideoControl(this);
    
    // 创建滤镜管理器
    filterManager = new FilterManager(this);
    
    setupUI();
    
    // 连接视频控制信号（在初始化前连接，以便接收错误信号）
    connectVideoControl();
    
    // 异步初始化VLC，不阻塞窗口显示
    // 初始化在后台进行，只在打开文件时确保完成
    videoControl->initializeAsync(videoWidget);
    
    // 监听初始化完成信号，设置滤镜管理器
    connect(videoControl, &VideoControl::initialized, this, [this]() {
        if (filterManager) {
            filterManager->setMediaPlayer(videoControl->getMediaPlayer());
            filterManager->setVLCInstance(videoControl->getVLCInstance());
        }
    });
}

MainWindow::~MainWindow()
{
    if (videoControl) {
        videoControl->release();
    }
}

void MainWindow::setupUI()
{
    centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    
    // 设置整体样式
    centralWidget->setStyleSheet(
        "QWidget {"
        "    background-color: #2b2b2b;"
        "    color: #ffffff;"
        "}"
        "QPushButton {"
        "    background-color: #3c3c3c;"
        "    border: 1px solid #555555;"
        "    border-radius: 4px;"
        "    padding: 8px 16px;"
        "    min-width: 80px;"
        "    font-size: 13px;"
        "}"
        "QPushButton:hover {"
        "    background-color: #4a4a4a;"
        "    border-color: #666666;"
        "}"
        "QPushButton:pressed {"
        "    background-color: #2a2a2a;"
        "}"
        "QPushButton:disabled {"
        "    background-color: #252525;"
        "    color: #666666;"
        "    border-color: #333333;"
        "}"
        "QSlider::groove:horizontal {"
        "    border: 1px solid #555555;"
        "    height: 6px;"
        "    background: #3c3c3c;"
        "    border-radius: 3px;"
        "}"
        "QSlider::handle:horizontal {"
        "    background: #0078d4;"
        "    border: 1px solid #005a9e;"
        "    width: 16px;"
        "    height: 16px;"
        "    margin: -6px 0;"
        "    border-radius: 8px;"
        "}"
        "QSlider::handle:horizontal:hover {"
        "    background: #1084d8;"
        "}"
        "QSlider::sub-page:horizontal {"
        "    background: #0078d4;"
        "    border-radius: 3px;"
        "}"
        "QLabel {"
        "    color: #ffffff;"
        "    font-size: 13px;"
        "}"
    );
    
    mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    
    // 视频显示区域
    videoWidget = new QWidget(this);
    videoWidget->setMinimumSize(800, 450);
    videoWidget->setStyleSheet("background-color: #000000; border: 1px solid #555555;");
    mainLayout->addWidget(videoWidget, 1);
    
    // 时间标签
    timeLabel = new QLabel("00:00 / 00:00", this);
    timeLabel->setAlignment(Qt::AlignCenter);
    timeLabel->setStyleSheet("font-size: 14px; padding: 5px;");
    mainLayout->addWidget(timeLabel);
    
    // 进度条
    positionSlider = new QSlider(Qt::Horizontal, this);
    positionSlider->setRange(0, 1000);
    positionSlider->setValue(0);
    positionSlider->setStyleSheet(
        "QSlider::groove:horizontal {"
        "    height: 8px;"
        "}"
        "QSlider::handle:horizontal {"
        "    width: 18px;"
        "    height: 18px;"
        "    margin: -6px 0;"
        "}"
    );
    connect(positionSlider, &QSlider::valueChanged, this, [this](int value) {
        if (positionSlider->isSliderDown()) {
            setPosition(value);
        }
    });
    mainLayout->addWidget(positionSlider);
    
    // 控制区域布局（按钮 + 音量控制）
    controlLayout = new QHBoxLayout();
    controlLayout->setSpacing(10);
    
    // 按钮布局
    buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(8);
    
    openButton = new QPushButton("打开文件", this);
    connect(openButton, &QPushButton::clicked, this, &MainWindow::openFile);
    buttonLayout->addWidget(openButton);
    
    playButton = new QPushButton("播放", this);
    connect(playButton, &QPushButton::clicked, this, &MainWindow::play);
    playButton->setEnabled(false);
    buttonLayout->addWidget(playButton);
    
    pauseButton = new QPushButton("暂停", this);
    connect(pauseButton, &QPushButton::clicked, this, &MainWindow::pause);
    pauseButton->setEnabled(false);
    buttonLayout->addWidget(pauseButton);
    
    stopButton = new QPushButton("停止", this);
    connect(stopButton, &QPushButton::clicked, this, &MainWindow::stop);
    stopButton->setEnabled(false);
    buttonLayout->addWidget(stopButton);
    
    // 暂时隐藏滤镜按钮
    filterButton = new QPushButton("滤镜", this);
    connect(filterButton, &QPushButton::clicked, this, &MainWindow::showFilterDialog);
    filterButton->setVisible(false);
    buttonLayout->addWidget(filterButton);
    
    buttonLayout->addStretch();
    controlLayout->addLayout(buttonLayout);
    
    // 音量控制
    volumeLabel = new QLabel("音量:", this);
    volumeLabel->setStyleSheet("min-width: 40px;");
    controlLayout->addWidget(volumeLabel);
    
    volumeSlider = new QSlider(Qt::Horizontal, this);
    volumeSlider->setRange(0, 100);
    volumeSlider->setValue(50);
    volumeSlider->setMaximumWidth(120);
    volumeSlider->setStyleSheet(
        "QSlider::groove:horizontal {"
        "    height: 6px;"
        "}"
        "QSlider::handle:horizontal {"
        "    width: 14px;"
        "    height: 14px;"
        "    margin: -5px 0;"
        "}"
    );
    connect(volumeSlider, &QSlider::valueChanged, this, &MainWindow::setVolume);
    controlLayout->addWidget(volumeSlider);
    
    QLabel *volumeValueLabel = new QLabel("50%", this);
    volumeValueLabel->setStyleSheet("min-width: 40px;");
    volumeValueLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    connect(volumeSlider, &QSlider::valueChanged, this, [volumeValueLabel](int value) {
        volumeValueLabel->setText(QString("%1%").arg(value));
    });
    controlLayout->addWidget(volumeValueLabel);
    
    mainLayout->addLayout(controlLayout);
    
    // 创建滤镜UI（但默认隐藏）
    setupFilterUI();
    
    setWindowTitle("VLC视频播放器");
    resize(900, 600);
}

void MainWindow::connectVideoControl()
{
    if (!videoControl) {
        return;
    }
    
    // 连接位置变化信号
    connect(videoControl, &VideoControl::positionChanged, this, &MainWindow::onPositionChanged);
    
    // 连接时间变化信号
    connect(videoControl, &VideoControl::timeChanged, this, &MainWindow::onTimeChanged);
    
    // 连接状态变化信号
    connect(videoControl, &VideoControl::stateChanged, this, &MainWindow::onStateChanged);
    
    // 连接播放完成信号
    connect(videoControl, &VideoControl::playbackFinished, this, &MainWindow::onPlaybackFinished);
    
    // 连接错误信号
    connect(videoControl, &VideoControl::errorOccurred, this, &MainWindow::onVideoError);
}

void MainWindow::openFile()
{
    QString fileName = QFileDialog::getOpenFileName(
        this,
        "选择视频文件",
        "",
        "视频文件 (*.mp4 *.avi *.mkv *.mov *.wmv *.flv *.webm *.m4v);;所有文件 (*.*)"
    );
    
    if (fileName.isEmpty()) {
        return;
    }
    
    if (!videoControl) {
        return;
    }
    
    // 加载媒体文件
    if (!videoControl->loadMedia(fileName)) {
        return; // 错误信息已通过信号发送
    }
    
    // 设置滤镜管理器
    if (filterManager) {
        filterManager->setMedia(videoControl->getMedia());
    }
    
    // 自动播放
    QTimer::singleShot(100, this, [this]() {
        play();
    });
}

void MainWindow::play()
{
    if (videoControl) {
        videoControl->play();
    }
}

void MainWindow::pause()
{
    if (videoControl) {
        videoControl->pause();
    }
}

void MainWindow::stop()
{
    if (videoControl) {
        videoControl->stop();
    }
}

void MainWindow::setPosition(int position)
{
    if (!videoControl) {
        return;
    }
    
    float pos = position / 1000.0f;
    videoControl->setPosition(pos);
}

void MainWindow::setVolume(int volume)
{
    if (videoControl) {
        videoControl->setVolume(volume);
    }
}

void MainWindow::onPositionChanged(float position)
{
    if (!positionSlider->isSliderDown()) {
        positionSlider->setValue(static_cast<int>(position * 1000));
    }
}

void MainWindow::onTimeChanged(qint64 currentTime, qint64 totalTime)
{
    QTime current(0, 0, 0);
    current = current.addMSecs(static_cast<int>(currentTime));
    
    QTime total(0, 0, 0);
    total = total.addMSecs(static_cast<int>(totalTime));
    
    QString timeStr = QString("%1 / %2")
        .arg(current.toString("mm:ss"))
        .arg(total.toString("mm:ss"));
    
    timeLabel->setText(timeStr);
}

void MainWindow::onStateChanged(bool isPlaying, bool isPaused)
{
    playButton->setEnabled(!isPlaying);
    pauseButton->setEnabled(isPlaying);
    stopButton->setEnabled(isPlaying || isPaused);
}

void MainWindow::onPlaybackFinished()
{
    playButton->setEnabled(true);
    pauseButton->setEnabled(false);
    positionSlider->setValue(0);
    timeLabel->setText("00:00 / 00:00");
}

void MainWindow::onVideoError(const QString &error)
{
    QMessageBox::critical(this, "错误", error);
}

void MainWindow::setupFilterUI()
{
    // 创建滤镜组
    filterGroupBox = new QGroupBox("FourPoint Correction", this);
    filterGroupBox->setCheckable(true);
    filterGroupBox->setChecked(false);
    QGridLayout *filterLayout = new QGridLayout(filterGroupBox);
    
    // 创建标签和输入框
    filterLayout->addWidget(new QLabel("Top Left X:", this), 0, 0);
    topLeftXSpinBox = new QDoubleSpinBox(this);
    topLeftXSpinBox->setRange(0.0, 1.0);
    topLeftXSpinBox->setSingleStep(0.01);
    topLeftXSpinBox->setValue(0.0);
    topLeftXSpinBox->setDecimals(3);
    filterLayout->addWidget(topLeftXSpinBox, 0, 1);
    
    filterLayout->addWidget(new QLabel("Top Left Y:", this), 0, 2);
    topLeftYSpinBox = new QDoubleSpinBox(this);
    topLeftYSpinBox->setRange(0.0, 1.0);
    topLeftYSpinBox->setSingleStep(0.01);
    topLeftYSpinBox->setValue(0.0);
    topLeftYSpinBox->setDecimals(3);
    filterLayout->addWidget(topLeftYSpinBox, 0, 3);
    
    filterLayout->addWidget(new QLabel("Top Right X:", this), 1, 0);
    topRightXSpinBox = new QDoubleSpinBox(this);
    topRightXSpinBox->setRange(0.0, 1.0);
    topRightXSpinBox->setSingleStep(0.01);
    topRightXSpinBox->setValue(1.0);
    topRightXSpinBox->setDecimals(3);
    filterLayout->addWidget(topRightXSpinBox, 1, 1);
    
    filterLayout->addWidget(new QLabel("Top Right Y:", this), 1, 2);
    topRightYSpinBox = new QDoubleSpinBox(this);
    topRightYSpinBox->setRange(0.0, 1.0);
    topRightYSpinBox->setSingleStep(0.01);
    topRightYSpinBox->setValue(0.0);
    topRightYSpinBox->setDecimals(3);
    filterLayout->addWidget(topRightYSpinBox, 1, 3);
    
    filterLayout->addWidget(new QLabel("Bottom Left X:", this), 2, 0);
    bottomLeftXSpinBox = new QDoubleSpinBox(this);
    bottomLeftXSpinBox->setRange(0.0, 1.0);
    bottomLeftXSpinBox->setSingleStep(0.01);
    bottomLeftXSpinBox->setValue(0.0);
    bottomLeftXSpinBox->setDecimals(3);
    filterLayout->addWidget(bottomLeftXSpinBox, 2, 1);
    
    filterLayout->addWidget(new QLabel("Bottom Left Y:", this), 2, 2);
    bottomLeftYSpinBox = new QDoubleSpinBox(this);
    bottomLeftYSpinBox->setRange(0.0, 1.0);
    bottomLeftYSpinBox->setSingleStep(0.01);
    bottomLeftYSpinBox->setValue(1.0);
    bottomLeftYSpinBox->setDecimals(3);
    filterLayout->addWidget(bottomLeftYSpinBox, 2, 3);
    
    filterLayout->addWidget(new QLabel("Bottom Right X:", this), 3, 0);
    bottomRightXSpinBox = new QDoubleSpinBox(this);
    bottomRightXSpinBox->setRange(0.0, 1.0);
    bottomRightXSpinBox->setSingleStep(0.01);
    bottomRightXSpinBox->setValue(1.0);
    bottomRightXSpinBox->setDecimals(3);
    filterLayout->addWidget(bottomRightXSpinBox, 3, 1);
    
    filterLayout->addWidget(new QLabel("Bottom Right Y:", this), 3, 2);
    bottomRightYSpinBox = new QDoubleSpinBox(this);
    bottomRightYSpinBox->setRange(0.0, 1.0);
    bottomRightYSpinBox->setSingleStep(0.01);
    bottomRightYSpinBox->setValue(1.0);
    bottomRightYSpinBox->setDecimals(3);
    filterLayout->addWidget(bottomRightYSpinBox, 3, 3);
    
    // 按钮
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    applyCorrectionButton = new QPushButton("Apply Correction", this);
    connect(applyCorrectionButton, &QPushButton::clicked, this, &MainWindow::applyFourPointCorrection);
    buttonLayout->addWidget(applyCorrectionButton);
    
    resetCorrectionButton = new QPushButton("Reset", this);
    connect(resetCorrectionButton, &QPushButton::clicked, this, &MainWindow::resetFourPointCorrection);
    buttonLayout->addWidget(resetCorrectionButton);
    
    buttonLayout->addStretch();
    filterLayout->addLayout(buttonLayout, 4, 0, 1, 4);
    
    // 连接值变化信号
    connect(topLeftXSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged), 
            this, &MainWindow::onCorrectionValueChanged);
    connect(topLeftYSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged), 
            this, &MainWindow::onCorrectionValueChanged);
    connect(topRightXSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged), 
            this, &MainWindow::onCorrectionValueChanged);
    connect(topRightYSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged), 
            this, &MainWindow::onCorrectionValueChanged);
    connect(bottomLeftXSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged), 
            this, &MainWindow::onCorrectionValueChanged);
    connect(bottomLeftYSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged), 
            this, &MainWindow::onCorrectionValueChanged);
    connect(bottomRightXSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged), 
            this, &MainWindow::onCorrectionValueChanged);
    connect(bottomRightYSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged), 
            this, &MainWindow::onCorrectionValueChanged);
    
    // 连接复选框
    connect(filterGroupBox, &QGroupBox::toggled, this, [this](bool checked) {
        if (!checked && filterManager && filterManager->isFourPointCorrectionActive()) {
            filterManager->removeFourPointCorrection();
        }
    });
    
    // 初始隐藏滤镜UI
    filterGroupBox->setVisible(false);
    mainLayout->addWidget(filterGroupBox);
}

void MainWindow::showFilterDialog()
{
    // 切换滤镜UI的显示/隐藏
    filterGroupBox->setVisible(!filterGroupBox->isVisible());
}

void MainWindow::applyFourPointCorrection()
{
    if (!filterManager || !videoControl || !videoControl->getMedia()) {
        QMessageBox::warning(this, "Warning", "Please load a video file first!");
        return;
    }
    
    // 获取四点坐标（归一化坐标，0-1范围）
    FourPointCorrection correction(
        QPointF(topLeftXSpinBox->value(), topLeftYSpinBox->value()),
        QPointF(topRightXSpinBox->value(), topRightYSpinBox->value()),
        QPointF(bottomLeftXSpinBox->value(), bottomLeftYSpinBox->value()),
        QPointF(bottomRightXSpinBox->value(), bottomRightYSpinBox->value())
    );
    
    // 应用校正
    filterManager->applyFourPointCorrection(correction);
    
    // 提示需要重新加载媒体
    QMessageBox::information(this, "Information", 
        "FourPoint Correction applied.\n"
        "Note: Due to VLC API limitations, some filter effects may require reloading the video to take effect.\n"
        "If the effect is not displayed immediately, please stop and restart the video playback.");
}

void MainWindow::resetFourPointCorrection()
{
    // 重置为默认值（矩形）
    topLeftXSpinBox->setValue(0.0);
    topLeftYSpinBox->setValue(0.0);
    topRightXSpinBox->setValue(1.0);
    topRightYSpinBox->setValue(0.0);
    bottomLeftXSpinBox->setValue(0.0);
    bottomLeftYSpinBox->setValue(1.0);
    bottomRightXSpinBox->setValue(1.0);
    bottomRightYSpinBox->setValue(1.0);
    
    // 移除滤镜
    if (filterManager) {
        filterManager->removeFourPointCorrection();
    }
}

void MainWindow::onCorrectionValueChanged()
{
    // 当值改变时，可以实时预览（如果需要）
    // 这里暂时不做处理，用户需要点击"应用校正"按钮
}

