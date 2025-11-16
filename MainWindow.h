#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPushButton>
#include <QSlider>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QTimer>
#include <QWidget>
#include <QGroupBox>
#include <QDoubleSpinBox>
#include <QGridLayout>
#include <QCheckBox>
#include "FilterManager.h"

#ifdef _WIN32
    #include <vlc/vlc.h>
#else
    #include <vlc/vlc.h>
#endif

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void openFile();
    void play();
    void pause();
    void stop();
    void updatePosition();
    void setPosition(int position);
    void updateTime();
    void showFilterDialog();
    void applyFourPointCorrection();
    void resetFourPointCorrection();
    void onCorrectionValueChanged();

private:
    void setupUI();
    void setupFilterUI();
    void setupVLC();
    void releaseVLC();
    
    // UI组件
    QWidget *centralWidget;
    QWidget *videoWidget;
    QPushButton *openButton;
    QPushButton *playButton;
    QPushButton *pauseButton;
    QPushButton *stopButton;
    QPushButton *filterButton;
    QSlider *positionSlider;
    QLabel *timeLabel;
    QVBoxLayout *mainLayout;
    QHBoxLayout *buttonLayout;
    QHBoxLayout *controlLayout;
    
    // 滤镜UI组件
    QGroupBox *filterGroupBox;
    QDoubleSpinBox *topLeftXSpinBox;
    QDoubleSpinBox *topLeftYSpinBox;
    QDoubleSpinBox *topRightXSpinBox;
    QDoubleSpinBox *topRightYSpinBox;
    QDoubleSpinBox *bottomLeftXSpinBox;
    QDoubleSpinBox *bottomLeftYSpinBox;
    QDoubleSpinBox *bottomRightXSpinBox;
    QDoubleSpinBox *bottomRightYSpinBox;
    QPushButton *applyCorrectionButton;
    QPushButton *resetCorrectionButton;
    QCheckBox *enableCorrectionCheckBox;
    
    // VLC组件
    libvlc_instance_t *vlcInstance;
    libvlc_media_player_t *mediaPlayer;
    libvlc_media_t *media;
    
    // 滤镜管理器
    FilterManager *filterManager;
    
    // 定时器
    QTimer *updateTimer;
    
    // 状态
    bool isPlaying;
    bool isPaused;
};

#endif // MAINWINDOW_H

