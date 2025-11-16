#ifndef FILTERMANAGER_H
#define FILTERMANAGER_H

#include <QObject>
#include <QPointF>
#include <QString>

#ifdef _WIN32
    #include <vlc/vlc.h>
#else
    #include <vlc/vlc.h>
#endif

// 四点几何校正结构
struct FourPointCorrection {
    QPointF topLeft;      // 左上角
    QPointF topRight;     // 右上角
    QPointF bottomLeft;   // 左下角
    QPointF bottomRight;  // 右下角
    
    FourPointCorrection() 
        : topLeft(0, 0)
        , topRight(1, 0)
        , bottomLeft(0, 1)
        , bottomRight(1, 1)
    {}
    
    FourPointCorrection(const QPointF& tl, const QPointF& tr, 
                       const QPointF& bl, const QPointF& br)
        : topLeft(tl)
        , topRight(tr)
        , bottomLeft(bl)
        , bottomRight(br)
    {}
};

class FilterManager : public QObject
{
    Q_OBJECT

public:
    explicit FilterManager(QObject *parent = nullptr);
    ~FilterManager();
    
    // 设置VLC媒体播放器和实例
    void setMediaPlayer(libvlc_media_player_t *player);
    void setVLCInstance(libvlc_instance_t *instance);
    void setMedia(libvlc_media_t *media);
    
    // 滤镜控制
    void applyFourPointCorrection(const FourPointCorrection &correction);
    void removeFourPointCorrection();
    bool isFourPointCorrectionActive() const { return fourPointActive; }
    
    // 获取当前校正参数
    FourPointCorrection getCurrentCorrection() const { return currentCorrection; }
    
    // 应用其他滤镜
    void applyFilter(const QString &filterName, const QString &options = "");
    void removeFilter(const QString &filterName);
    void clearAllFilters();

signals:
    void filterApplied(const QString &filterName);
    void filterRemoved(const QString &filterName);
    
private:
    // 生成四点几何校正的shader代码
    QString generatePerspectiveShader(const FourPointCorrection &correction);
    
    // 应用滤镜到媒体
    void applyFilterToMedia(const QString &filterOption);
    
    libvlc_media_player_t *mediaPlayer;
    libvlc_media_t *media;
    libvlc_instance_t *vlcInstance;
    
    bool fourPointActive;
    FourPointCorrection currentCorrection;
    QStringList activeFilters;
};

#endif // FILTERMANAGER_H

