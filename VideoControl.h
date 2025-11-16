#ifndef VIDEOCONTROL_H
#define VIDEOCONTROL_H

#include <QObject>
#include <QTimer>
#include <QTime>
#include <QWidget>
#include <QString>
#include <QThread>
#include <QMutex>

#ifdef _WIN32
    #include <vlc/vlc.h>
#else
    #include <vlc/vlc.h>
#endif

class FilterManager;

class VideoControl : public QObject
{
    Q_OBJECT

public:
    explicit VideoControl(QObject *parent = nullptr);
    ~VideoControl();

    // 初始化VLC（异步，不阻塞）
    void initializeAsync(QWidget *videoWidget);
    
    // 同步初始化VLC（阻塞，仅在必要时使用）
    bool initialize(QWidget *videoWidget);
    
    // 确保VLC已初始化（如果未初始化则等待）
    bool ensureInitialized();
    
    // 释放VLC资源
    void release();
    
    // 加载媒体文件
    bool loadMedia(const QString &filePath);
    
    // 检查是否已初始化
    bool isInitialized() const { return m_isInitialized; }
    
    // 播放控制
    void play();
    void pause();
    void stop();
    
    // 位置控制
    void setPosition(float position); // 0.0 - 1.0
    float getPosition() const;
    
    // 音量控制
    void setVolume(int volume); // 0 - 100
    int getVolume() const;
    
    // 时间信息
    qint64 getCurrentTime() const; // 毫秒
    qint64 getTotalTime() const;   // 毫秒
    
    // 状态查询
    bool isPlaying() const;
    bool isPaused() const;
    
    // 获取VLC对象（用于FilterManager）
    libvlc_media_player_t* getMediaPlayer() const { return mediaPlayer; }
    libvlc_instance_t* getVLCInstance() const { return vlcInstance; }
    libvlc_media_t* getMedia() const { return media; }

signals:
    // 状态变化信号
    void positionChanged(float position); // 0.0 - 1.0
    void timeChanged(qint64 currentTime, qint64 totalTime);
    void stateChanged(bool isPlaying, bool isPaused);
    void playbackFinished();
    void errorOccurred(const QString &error);
    void initialized(); // VLC初始化完成信号

private slots:
    void updatePosition();
    void onInitThreadFinished();
    void finishInitialization();

private:
    void setupUpdateTimer();
    void stopUpdateTimer();
    
    // VLC组件
    libvlc_instance_t *vlcInstance;
    libvlc_media_player_t *mediaPlayer;
    libvlc_media_t *media;
    QWidget *videoWidget;
    
    // 定时器
    QTimer *updateTimer;
    
    // 初始化线程
    QThread *initThread;
    QMutex initMutex;
    
    // 状态
    bool m_isPlaying;
    bool m_isPaused;
    bool m_isInitialized;
    bool m_isInitializing;
};

#endif // VIDEOCONTROL_H

