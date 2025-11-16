#include "MainWindow.h"
#include <QMessageBox>
#include <QTime>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QUrl>
#include <vector>
#ifdef _WIN32
    #include <stdlib.h>  // for _putenv_s
#else
    #include <cstdlib>   // for setenv
#endif

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , vlcInstance(nullptr)
    , mediaPlayer(nullptr)
    , media(nullptr)
    , filterManager(nullptr)
    , isPlaying(false)
    , isPaused(false)
{
    // 创建滤镜管理器
    filterManager = new FilterManager(this);
    
    setupUI();
    setupVLC();
    
    // 创建定时器用于更新进度条
    updateTimer = new QTimer(this);
    connect(updateTimer, &QTimer::timeout, this, &MainWindow::updatePosition);
    updateTimer->start(100); // 每100ms更新一次
}

MainWindow::~MainWindow()
{
    releaseVLC();
}

void MainWindow::setupUI()
{
    centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    
    mainLayout = new QVBoxLayout(centralWidget);
    
    // 视频显示区域
    videoWidget = new QWidget(this);
    videoWidget->setMinimumSize(640, 480);
    videoWidget->setStyleSheet("background-color: black;");
    mainLayout->addWidget(videoWidget);
    
    // 时间标签
    timeLabel = new QLabel("00:00 / 00:00", this);
    timeLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(timeLabel);
    
    // 进度条
    positionSlider = new QSlider(Qt::Horizontal, this);
    positionSlider->setRange(0, 1000);
    positionSlider->setValue(0);
    connect(positionSlider, &QSlider::sliderPressed, this, [this]() {
        if (updateTimer) updateTimer->stop();
    });
    connect(positionSlider, &QSlider::sliderReleased, this, [this]() {
        setPosition(positionSlider->value());
        if (updateTimer) updateTimer->start(100);
    });
    connect(positionSlider, &QSlider::valueChanged, this, [this](int value) {
        if (positionSlider->isSliderDown()) {
            setPosition(value);
        }
    });
    mainLayout->addWidget(positionSlider);
    
    // 按钮布局
    buttonLayout = new QHBoxLayout();
    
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
    
    filterButton = new QPushButton("滤镜", this);
    connect(filterButton, &QPushButton::clicked, this, &MainWindow::showFilterDialog);
    buttonLayout->addWidget(filterButton);
    
    buttonLayout->addStretch();
    mainLayout->addLayout(buttonLayout);
    
    // 创建滤镜UI
    setupFilterUI();
    
    setWindowTitle("VLC Video Player");
    resize(800, 700);
}

void MainWindow::setupVLC()
{
    // 获取可执行文件目录
    QString appDir = QCoreApplication::applicationDirPath();
    QString vlcPluginsPath = appDir + "/vlc/plugins";
    
    // 如果plugins目录不存在，尝试其他位置
    if (!QDir(vlcPluginsPath).exists()) {
        vlcPluginsPath = appDir + "/plugins";
    }
    
    // 检查必要的文件是否存在
    bool dllExists = QFile::exists(appDir + "/libvlc.dll") && QFile::exists(appDir + "/libvlccore.dll");
    bool pluginsExist = QDir(vlcPluginsPath).exists();
    
    // 设置VLC插件路径环境变量（VLC会读取这个环境变量）
    if (pluginsExist) {
        QString nativePath = QDir::toNativeSeparators(vlcPluginsPath);
        QByteArray pathBytes = nativePath.toUtf8();
        #ifdef _WIN32
            _putenv_s("VLC_PLUGIN_PATH", pathBytes.constData());
        #else
            setenv("VLC_PLUGIN_PATH", pathBytes.constData(), 1);
        #endif
    }
    
    // 构建VLC初始化参数
    std::vector<const char*> vlc_args;
    vlc_args.push_back("--intf");
    vlc_args.push_back("dummy");
    vlc_args.push_back("--no-video-title-show");
    vlc_args.push_back("--quiet");
    vlc_args.push_back("--ignore-config");  // 忽略配置文件
    vlc_args.push_back("--no-plugins-cache");  // 不使用插件缓存
    
    // 尝试初始化VLC
    vlcInstance = libvlc_new(static_cast<int>(vlc_args.size()), vlc_args.data());
    
    if (!vlcInstance) {
        QString errorMsg = QString("Failed to initialize VLC library!\n\n");
        errorMsg += QString("Diagnostic information:\n");
        errorMsg += QString("Application directory: %1\n").arg(appDir);
        errorMsg += QString("libvlc.dll exists: %1\n").arg(dllExists ? "Yes" : "No");
        errorMsg += QString("libvlccore.dll exists: %1\n").arg(QFile::exists(appDir + "/libvlccore.dll") ? "Yes" : "No");
        errorMsg += QString("Plugins directory exists: %1\n").arg(pluginsExist ? "Yes" : "No");
        if (pluginsExist) {
            errorMsg += QString("Plugins path: %1\n").arg(vlcPluginsPath);
        }
        errorMsg += QString("\nPossible solutions:\n");
        errorMsg += QString("1. Ensure all VLC DLL dependencies are present\n");
        errorMsg += QString("2. Check if Visual C++ Redistributable is installed\n");
        errorMsg += QString("3. Try running the application as administrator");
        
        QMessageBox::critical(this, "Error", errorMsg);
        return;
    }
    
    // 创建媒体播放器
    mediaPlayer = libvlc_media_player_new(vlcInstance);
    
    if (!mediaPlayer) {
        QMessageBox::critical(this, "Error", "Failed to create VLC media player!\nPlease ensure VLC is installed.");
        return;
    }
    
    // 设置滤镜管理器的媒体播放器和VLC实例
    if (filterManager) {
        filterManager->setMediaPlayer(mediaPlayer);
        filterManager->setVLCInstance(vlcInstance);
    }
    
    // 设置视频输出窗口（Windows使用HWND）
#ifdef _WIN32
    libvlc_media_player_set_hwnd(mediaPlayer, (void*)videoWidget->winId());
#elif defined(__linux__)
    libvlc_media_player_set_xwindow(mediaPlayer, videoWidget->winId());
#elif defined(__APPLE__)
    libvlc_media_player_set_nsobject(mediaPlayer, (void*)videoWidget->winId());
#endif
}

void MainWindow::releaseVLC()
{
    if (media) {
        libvlc_media_release(media);
        media = nullptr;
    }
    
    if (mediaPlayer) {
        libvlc_media_player_stop(mediaPlayer);
        libvlc_media_player_release(mediaPlayer);
        mediaPlayer = nullptr;
    }
    
    if (vlcInstance) {
        libvlc_release(vlcInstance);
        vlcInstance = nullptr;
    }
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
    
    // 检查文件是否存在
    if (!QFile::exists(fileName)) {
        QMessageBox::critical(this, "错误", QString("文件不存在：\n%1").arg(fileName));
        return;
    }
    
    // 释放之前的媒体
    if (media) {
        libvlc_media_release(media);
        media = nullptr;
    }
    
    // 将文件路径转换为本地编码（Windows下使用本地编码）
    // 使用file://协议格式，这样VLC可以正确处理路径
    QString fileUrl = QUrl::fromLocalFile(fileName).toString();
    QByteArray fileUrlBytes = fileUrl.toUtf8();
    
    // 使用libvlc_media_new_location创建媒体（推荐方式）
    media = libvlc_media_new_location(vlcInstance, fileUrlBytes.constData());
    
    // 如果失败，尝试使用路径方式
    if (!media) {
        // 转换为Windows本地路径格式
        QString nativePath = QDir::toNativeSeparators(fileName);
        QByteArray pathBytes = nativePath.toUtf8();
        media = libvlc_media_new_path(vlcInstance, pathBytes.constData());
    }
    
    if (!media) {
        QString errorMsg = QString("无法加载媒体文件！\n\n")
                          + QString("文件路径: %1\n").arg(fileName)
                          + QString("文件URL: %1\n").arg(fileUrl)
                          + QString("\n可能的原因：\n")
                          + QString("1. 文件格式不支持\n")
                          + QString("2. 文件已损坏\n")
                          + QString("3. VLC插件缺失");
        QMessageBox::critical(this, "错误", errorMsg);
        return;
    }
    
    // 设置媒体到滤镜管理器
    if (filterManager) {
        filterManager->setMedia(media);
    }
    
    // 设置媒体到播放器
    libvlc_media_player_set_media(mediaPlayer, media);
    
    // 启用播放控制按钮
    playButton->setEnabled(true);
    pauseButton->setEnabled(false);
    stopButton->setEnabled(true);
    
    isPlaying = false;
    isPaused = false;
    
    positionSlider->setValue(0);
    timeLabel->setText("00:00 / 00:00");
}

void MainWindow::play()
{
    if (!mediaPlayer) {
        return;
    }
    
    if (isPaused) {
        // 如果已暂停，则继续播放
        libvlc_media_player_play(mediaPlayer);
        isPaused = false;
        isPlaying = true;
    } else if (!isPlaying) {
        // 如果未播放，则开始播放
        int ret = libvlc_media_player_play(mediaPlayer);
        if (ret == 0) {
            isPlaying = true;
            isPaused = false;
        } else {
            QMessageBox::warning(this, "Warning", "Failed to play media!");
            return;
        }
    }
    
    playButton->setEnabled(false);
    pauseButton->setEnabled(true);
}

void MainWindow::pause()
{
    if (!mediaPlayer || !isPlaying) {
        return;
    }
    
    libvlc_media_player_pause(mediaPlayer);
    isPaused = true;
    isPlaying = false;
    
    playButton->setEnabled(true);
    pauseButton->setEnabled(false);
}

void MainWindow::stop()
{
    if (!mediaPlayer) {
        return;
    }
    
    libvlc_media_player_stop(mediaPlayer);
    isPlaying = false;
    isPaused = false;
    
    positionSlider->setValue(0);
    timeLabel->setText("00:00 / 00:00");
    
    playButton->setEnabled(true);
    pauseButton->setEnabled(false);
}

void MainWindow::updatePosition()
{
    if (!mediaPlayer || !isPlaying) {
        return;
    }
    
    // 检查播放状态
    libvlc_state_t state = libvlc_media_player_get_state(mediaPlayer);
    if (state == libvlc_Ended || state == libvlc_Error || state == libvlc_Stopped) {
        isPlaying = false;
        isPaused = false;
        playButton->setEnabled(true);
        pauseButton->setEnabled(false);
        positionSlider->setValue(0);
        return;
    }
    
    // 更新进度条
    float pos = libvlc_media_player_get_position(mediaPlayer);
    if (pos >= 0.0f && pos <= 1.0f && !positionSlider->isSliderDown()) {
        positionSlider->setValue(static_cast<int>(pos * 1000));
    }
    
    // 更新时间标签
    updateTime();
}

void MainWindow::setPosition(int position)
{
    if (!mediaPlayer) {
        return;
    }
    
    float pos = position / 1000.0f;
    libvlc_media_player_set_position(mediaPlayer, pos);
}

void MainWindow::updateTime()
{
    if (!mediaPlayer) {
        return;
    }
    
    libvlc_time_t currentTime = libvlc_media_player_get_time(mediaPlayer);
    libvlc_time_t totalTime = libvlc_media_player_get_length(mediaPlayer);
    
    if (currentTime < 0) currentTime = 0;
    if (totalTime < 0) totalTime = 0;
    
    QTime current(0, 0, 0);
    current = current.addMSecs(static_cast<int>(currentTime));
    
    QTime total(0, 0, 0);
    total = total.addMSecs(static_cast<int>(totalTime));
    
    QString timeStr = QString("%1 / %2")
        .arg(current.toString("mm:ss"))
        .arg(total.toString("mm:ss"));
    
    timeLabel->setText(timeStr);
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
    if (!filterManager || !media) {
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

