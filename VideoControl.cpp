#include "VideoControl.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QUrl>
#include <QEventLoop>
#include <QMutexLocker>
#include <vector>
#ifdef _WIN32
    #include <stdlib.h>  // for _putenv_s
#else
    #include <cstdlib>   // for setenv
#endif

VideoControl::VideoControl(QObject *parent)
    : QObject(parent)
    , vlcInstance(nullptr)
    , mediaPlayer(nullptr)
    , media(nullptr)
    , videoWidget(nullptr)
    , updateTimer(nullptr)
    , initThread(nullptr)
    , m_isPlaying(false)
    , m_isPaused(false)
    , m_isInitialized(false)
    , m_isInitializing(false)
{
    updateTimer = new QTimer(this);
    connect(updateTimer, &QTimer::timeout, this, &VideoControl::updatePosition);
}

VideoControl::~VideoControl()
{
    release();
}

// 工作对象类，用于在线程中执行初始化
class VLCInitWorker : public QObject
{
    Q_OBJECT
public:
    VLCInitWorker(VideoControl *control, QMutex *mutex) 
        : m_control(control), m_mutex(mutex) {}
    
public slots:
    void doWork()
    {
        QMutexLocker locker(m_mutex);
        
        // 设置VLC插件路径（减少搜索时间）
        QString appDir = QCoreApplication::applicationDirPath();
        QString vlcPluginsPath = appDir + "/plugins";
            
        // 如果找到插件目录，设置环境变量
        if (QDir(vlcPluginsPath).exists()) {
            QString nativePath = QDir::toNativeSeparators(vlcPluginsPath);
            QByteArray pathBytes = nativePath.toUtf8();
            #ifdef _WIN32
                _putenv_s("VLC_PLUGIN_PATH", pathBytes.constData());
            #else
                setenv("VLC_PLUGIN_PATH", pathBytes.constData(), 1);
            #endif
        }
            
        // 初始化VLC实例（这是耗时的操作，在后台线程执行）
        std::vector<const char*> vlc_args;
        vlc_args.push_back("--intf");
        vlc_args.push_back("dummy");
        vlc_args.push_back("--no-video-title-show");
        vlc_args.push_back("--quiet");
        vlc_args.push_back("--ignore-config");
        
        libvlc_instance_t *instance = libvlc_new(static_cast<int>(vlc_args.size()), vlc_args.data());
        
        if (!instance) {
            QMetaObject::invokeMethod(m_control, "errorOccurred", Qt::QueuedConnection,
                                      Q_ARG(QString, "Failed to initialize VLC library"));
            emit finished();
            return;
        }
        
        // 创建媒体播放器
        libvlc_media_player_t *player = libvlc_media_player_new(instance);
        
        if (!player) {
            libvlc_release(instance);
            QMetaObject::invokeMethod(m_control, "errorOccurred", Qt::QueuedConnection,
                                      Q_ARG(QString, "Failed to create VLC media player"));
            emit finished();
            return;
        }
        
        // 通过信号传递结果到主线程
        emit initComplete(instance, player);
        emit finished();
    }
    
signals:
    void initComplete(libvlc_instance_t *instance, libvlc_media_player_t *player);
    void finished();
    
private:
    VideoControl *m_control;
    QMutex *m_mutex;
};

void VideoControl::initializeAsync(QWidget *widget)
{
    if (m_isInitialized || m_isInitializing) {
        return; // 已经初始化或正在初始化
    }
    
    if (!widget) {
        emit errorOccurred("Invalid video widget");
        return;
    }
    
    videoWidget = widget;
    m_isInitializing = true;
    
    // 创建后台线程执行耗时的VLC初始化
    initThread = new QThread(this);
    
    // 创建工作对象
    VLCInitWorker *worker = new VLCInitWorker(this, &initMutex);
    worker->moveToThread(initThread);
    
    // 连接信号
    connect(initThread, &QThread::started, worker, &VLCInitWorker::doWork);
    connect(worker, &VLCInitWorker::initComplete, this, [this](libvlc_instance_t *instance, libvlc_media_player_t *player) {
        // 在主线程中接收结果
        vlcInstance = instance;
        mediaPlayer = player;
        finishInitialization();
    });
    connect(worker, &VLCInitWorker::finished, initThread, &QThread::quit);
    connect(worker, &VLCInitWorker::finished, worker, &VLCInitWorker::deleteLater);
    connect(initThread, &QThread::finished, this, &VideoControl::onInitThreadFinished);
    connect(initThread, &QThread::finished, initThread, &QThread::deleteLater);
    
    // 启动线程
    initThread->start();
}

void VideoControl::finishInitialization()
{
    // 这个函数在主线程中执行，用于设置窗口句柄等UI相关操作
    if (!vlcInstance || !mediaPlayer || !videoWidget) {
        m_isInitializing = false;
        emit errorOccurred("Initialization failed");
        return;
    }
    
    // 设置视频输出窗口（必须在主线程中执行）
#ifdef _WIN32
    libvlc_media_player_set_hwnd(mediaPlayer, (void*)videoWidget->winId());
#elif defined(__linux__)
    libvlc_media_player_set_xwindow(mediaPlayer, videoWidget->winId());
#elif defined(__APPLE__)
    libvlc_media_player_set_nsobject(mediaPlayer, (void*)videoWidget->winId());
#endif
    
    // 设置初始音量
    libvlc_audio_set_volume(mediaPlayer, 50);
    
    setupUpdateTimer();
    
    m_isInitialized = true;
    m_isInitializing = false;
    
    emit initialized();
}

void VideoControl::onInitThreadFinished()
{
    // 线程结束后的清理工作
    if (initThread) {
        initThread->deleteLater();
        initThread = nullptr;
    }
}

bool VideoControl::initialize(QWidget *widget)
{
    if (!widget) {
        emit errorOccurred("Invalid video widget");
        return false;
    }
    
    // 设置VLC插件路径（减少搜索时间）
    QString appDir = QCoreApplication::applicationDirPath();
    QString vlcPluginsPath = appDir + "/plugins";
        
    // 如果找到插件目录，设置环境变量
    if (QDir(vlcPluginsPath).exists()) {
        QString nativePath = QDir::toNativeSeparators(vlcPluginsPath);
        QByteArray pathBytes = nativePath.toUtf8();
        #ifdef _WIN32
            _putenv_s("VLC_PLUGIN_PATH", pathBytes.constData());
        #else
            setenv("VLC_PLUGIN_PATH", pathBytes.constData(), 1);
        #endif
    }
        
    // 初始化VLC实例
    // 注意：移除了 --no-plugins-cache，使用插件缓存可以大幅提升启动速度
    std::vector<const char*> vlc_args;
    vlc_args.push_back("--intf");
    vlc_args.push_back("dummy");
    vlc_args.push_back("--no-video-title-show");
    vlc_args.push_back("--quiet");
    vlc_args.push_back("--ignore-config");
    // 不再使用 --no-plugins-cache，让VLC使用插件缓存以加快启动速度
    
    vlcInstance = libvlc_new(static_cast<int>(vlc_args.size()), vlc_args.data());
    
    if (!vlcInstance) {
        emit errorOccurred("Failed to initialize VLC library");
        return false;
    }
    
    // 创建媒体播放器
    mediaPlayer = libvlc_media_player_new(vlcInstance);
    
    if (!mediaPlayer) {
        emit errorOccurred("Failed to create VLC media player");
        libvlc_release(vlcInstance);
        vlcInstance = nullptr;
        return false;
    }
    
    // 设置视频输出窗口
#ifdef _WIN32
    libvlc_media_player_set_hwnd(mediaPlayer, (void*)videoWidget->winId());
#elif defined(__linux__)
    libvlc_media_player_set_xwindow(mediaPlayer, videoWidget->winId());
#elif defined(__APPLE__)
    libvlc_media_player_set_nsobject(mediaPlayer, (void*)videoWidget->winId());
#endif
    
    // 设置初始音量
    libvlc_audio_set_volume(mediaPlayer, 50);
    
    setupUpdateTimer();
    
    return true;
}

bool VideoControl::ensureInitialized()
{
    // 如果已经初始化，直接返回
    if (m_isInitialized) {
        return true;
    }
    
    // 如果正在初始化，等待完成
    if (m_isInitializing) {
        // 创建一个事件循环等待初始化完成
        QEventLoop loop;
        connect(this, &VideoControl::initialized, &loop, &QEventLoop::quit);
        connect(this, &VideoControl::errorOccurred, &loop, &QEventLoop::quit);
        
        // 设置超时（5秒）
        QTimer::singleShot(5000, &loop, &QEventLoop::quit);
        
        loop.exec();
        
        return m_isInitialized;
    }
    
    // 如果未开始初始化，立即同步初始化
    if (videoWidget) {
        bool success = initialize(videoWidget);
        if (success) {
            m_isInitialized = true;
            emit initialized();
        }
        return success;
    }
    
    return false;
}

void VideoControl::release()
{
    stopUpdateTimer();
    
    // 等待初始化线程完成
    if (initThread && initThread->isRunning()) {
        initThread->quit();
        initThread->wait(3000); // 等待最多3秒
    }
    
    QMutexLocker locker(&initMutex);
    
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
    
    videoWidget = nullptr;
    m_isPlaying = false;
    m_isPaused = false;
    m_isInitialized = false;
    m_isInitializing = false;
}

bool VideoControl::loadMedia(const QString &filePath)
{
    // 确保VLC已初始化
    if (!ensureInitialized()) {
        emit errorOccurred("VLC initialization failed or timeout");
        return false;
    }
    
    if (!vlcInstance || !mediaPlayer) {
        emit errorOccurred("VLC not initialized");
        return false;
    }
    
    if (filePath.isEmpty()) {
        emit errorOccurred("File path is empty");
        return false;
    }
    
    if (!QFile::exists(filePath)) {
        emit errorOccurred(QString("File does not exist: %1").arg(filePath));
        return false;
    }
    
    // 释放之前的媒体
    if (media) {
        libvlc_media_release(media);
        media = nullptr;
    }
    
    // 创建新的媒体
    QString fileUrl = QUrl::fromLocalFile(filePath).toString();
    QByteArray fileUrlBytes = fileUrl.toUtf8();
    
    media = libvlc_media_new_location(vlcInstance, fileUrlBytes.constData());
    
    if (!media) {
        QString nativePath = QDir::toNativeSeparators(filePath);
        QByteArray pathBytes = nativePath.toUtf8();
        media = libvlc_media_new_path(vlcInstance, pathBytes.constData());
    }
    
    if (!media) {
        emit errorOccurred(QString("Failed to load media file: %1").arg(filePath));
        return false;
    }
    
    // 设置媒体到播放器
    libvlc_media_player_set_media(mediaPlayer, media);
    
    m_isPlaying = false;
    m_isPaused = false;
    
    emit positionChanged(0.0f);
    emit timeChanged(0, 0);
    emit stateChanged(false, false);
    
    return true;
}

void VideoControl::play()
{
    if (!mediaPlayer) {
        return;
    }
    
    if (m_isPaused) {
        libvlc_media_player_play(mediaPlayer);
        m_isPaused = false;
        m_isPlaying = true;
    } else if (!m_isPlaying) {
        int ret = libvlc_media_player_play(mediaPlayer);
        if (ret == 0) {
            m_isPlaying = true;
            m_isPaused = false;
        } else {
            emit errorOccurred("Failed to play media");
            return;
        }
    }
    
    emit stateChanged(m_isPlaying, m_isPaused);
}

void VideoControl::pause()
{
    if (!mediaPlayer || !m_isPlaying) {
        return;
    }
    
    libvlc_media_player_pause(mediaPlayer);
    m_isPaused = true;
    m_isPlaying = false;
    
    emit stateChanged(m_isPlaying, m_isPaused);
}

void VideoControl::stop()
{
    if (!mediaPlayer) {
        return;
    }
    
    libvlc_media_player_stop(mediaPlayer);
    m_isPlaying = false;
    m_isPaused = false;
    
    emit positionChanged(0.0f);
    emit timeChanged(0, 0);
    emit stateChanged(false, false);
}

void VideoControl::setPosition(float position)
{
    if (!mediaPlayer) {
        return;
    }
    
    if (position < 0.0f) position = 0.0f;
    if (position > 1.0f) position = 1.0f;
    
    libvlc_media_player_set_position(mediaPlayer, position);
}

float VideoControl::getPosition() const
{
    if (!mediaPlayer) {
        return 0.0f;
    }
    
    float pos = libvlc_media_player_get_position(mediaPlayer);
    if (pos < 0.0f) pos = 0.0f;
    if (pos > 1.0f) pos = 1.0f;
    
    return pos;
}

void VideoControl::setVolume(int volume)
{
    if (!mediaPlayer) {
        return;
    }
    
    if (volume < 0) volume = 0;
    if (volume > 100) volume = 100;
    
    libvlc_audio_set_volume(mediaPlayer, volume);
}

int VideoControl::getVolume() const
{
    if (!mediaPlayer) {
        return 0;
    }
    
    return libvlc_audio_get_volume(mediaPlayer);
}

qint64 VideoControl::getCurrentTime() const
{
    if (!mediaPlayer) {
        return 0;
    }
    
    libvlc_time_t time = libvlc_media_player_get_time(mediaPlayer);
    return time < 0 ? 0 : static_cast<qint64>(time);
}

qint64 VideoControl::getTotalTime() const
{
    if (!mediaPlayer) {
        return 0;
    }
    
    libvlc_time_t time = libvlc_media_player_get_length(mediaPlayer);
    return time < 0 ? 0 : static_cast<qint64>(time);
}

bool VideoControl::isPlaying() const
{
    return m_isPlaying;
}

bool VideoControl::isPaused() const
{
    return m_isPaused;
}

void VideoControl::updatePosition()
{
    if (!mediaPlayer || !m_isPlaying) {
        return;
    }
    
    libvlc_state_t state = libvlc_media_player_get_state(mediaPlayer);
    if (state == libvlc_Ended || state == libvlc_Error || state == libvlc_Stopped) {
        m_isPlaying = false;
        m_isPaused = false;
        emit positionChanged(0.0f);
        emit timeChanged(0, 0);
        emit stateChanged(false, false);
        emit playbackFinished();
        return;
    }
    
    // 更新位置
    float pos = libvlc_media_player_get_position(mediaPlayer);
    if (pos >= 0.0f && pos <= 1.0f) {
        emit positionChanged(pos);
    }
    
    // 更新时间
    libvlc_time_t currentTime = libvlc_media_player_get_time(mediaPlayer);
    libvlc_time_t totalTime = libvlc_media_player_get_length(mediaPlayer);
    
    if (currentTime < 0) currentTime = 0;
    if (totalTime < 0) totalTime = 0;
    
    emit timeChanged(static_cast<qint64>(currentTime), static_cast<qint64>(totalTime));
}

void VideoControl::setupUpdateTimer()
{
    if (updateTimer) {
        updateTimer->start(100); // 每100ms更新一次
    }
}

void VideoControl::stopUpdateTimer()
{
    if (updateTimer) {
        updateTimer->stop();
    }
}

// MOC include for VLCInitWorker class defined in this file
#include "VideoControl.moc"

