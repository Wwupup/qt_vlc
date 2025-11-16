#include "FilterManager.h"
#include <QStringList>

FilterManager::FilterManager(QObject *parent)
    : QObject(parent)
    , mediaPlayer(nullptr)
    , media(nullptr)
    , vlcInstance(nullptr)
    , fourPointActive(false)
{
}

FilterManager::~FilterManager()
{
    clearAllFilters();
}

void FilterManager::setMediaPlayer(libvlc_media_player_t *player)
{
    mediaPlayer = player;
}

void FilterManager::setVLCInstance(libvlc_instance_t *instance)
{
    vlcInstance = instance;
}

void FilterManager::setMedia(libvlc_media_t *m)
{
    media = m;
}

void FilterManager::applyFourPointCorrection(const FourPointCorrection &correction)
{
    if (!media) {
        return;
    }
    
    if (fourPointActive) {
        removeFourPointCorrection();
    }
    
    currentCorrection = correction;
    
    QString glslOption = QString(":video-filter=glsl");
    applyFilterToMedia(glslOption);
    
    fourPointActive = true;
    emit filterApplied("four-point-correction");
}

void FilterManager::removeFourPointCorrection()
{
    if (!fourPointActive) {
        return;
    }
    
    fourPointActive = false;
    currentCorrection = FourPointCorrection();
    emit filterRemoved("four-point-correction");
}

QString FilterManager::generatePerspectiveShader(const FourPointCorrection &correction)
{
    QString shader = R"(
        #version 330
        uniform sampler2D tex;
        uniform vec2 topLeft;
        uniform vec2 topRight;
        uniform vec2 bottomLeft;
        uniform vec2 bottomRight;
        
        in vec2 texCoord;
        out vec4 fragColor;
        
        void main() {
            // 透视变换计算
            vec2 coord = texCoord;
            // 这里需要实现完整的透视变换算法
            fragColor = texture(tex, coord);
        }
    )";
    
    return shader;
}

void FilterManager::applyFilter(const QString &filterName, const QString &options)
{
    if (!media) {
        return;
    }
    
    QString filterOption;
    if (options.isEmpty()) {
        filterOption = QString(":video-filter=%1").arg(filterName);
    } else {
        filterOption = QString(":video-filter=%1{%2}").arg(filterName, options);
    }
    
    applyFilterToMedia(filterOption);
    activeFilters.append(filterName);
}

void FilterManager::removeFilter(const QString &filterName)
{
    if (!activeFilters.contains(filterName)) {
        return;
    }
    
    activeFilters.removeAll(filterName);
}

void FilterManager::clearAllFilters()
{
    if (fourPointActive) {
        removeFourPointCorrection();
    }
    
    activeFilters.clear();
}

void FilterManager::applyFilterToMedia(const QString &filterOption)
{
    if (!media) {
        return;
    }
    
    libvlc_media_add_option(media, filterOption.toUtf8().constData());
}

