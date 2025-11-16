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
#include "VideoControl.h"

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
    void setPosition(int position);
    void setVolume(int volume);
    void onPositionChanged(float position);
    void onTimeChanged(qint64 currentTime, qint64 totalTime);
    void onStateChanged(bool isPlaying, bool isPaused);
    void onPlaybackFinished();
    void onVideoError(const QString &error);
    void showFilterDialog();
    void applyFourPointCorrection();
    void resetFourPointCorrection();
    void onCorrectionValueChanged();

private:
    void setupUI();
    void setupFilterUI();
    void connectVideoControl();
    
    // UI组件
    QWidget *centralWidget;
    QWidget *videoWidget;
    QPushButton *openButton;
    QPushButton *playButton;
    QPushButton *pauseButton;
    QPushButton *stopButton;
    QPushButton *filterButton;
    QSlider *positionSlider;
    QSlider *volumeSlider;
    QLabel *timeLabel;
    QLabel *volumeLabel;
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
    
    // 视频控制
    VideoControl *videoControl;
    
    // 滤镜管理器
    FilterManager *filterManager;
};

#endif // MAINWINDOW_H

