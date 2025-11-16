# VLC视频播放器

基于Qt6和VLC的简易视频播放器，支持基本的视频播放功能。

## 功能特性

### 基本播放功能
- ✅ 加载视频文件（支持多种格式：mp4, avi, mkv, mov, wmv, flv, webm, m4v等）
- ✅ 播放/暂停控制
- ✅ 停止播放
- ✅ 进度条拖动控制
- ✅ 时间显示（当前时间/总时长）

### 滤镜功能
- ✅ 四点几何校正滤镜
  - 支持透视变形校正
  - 可调整四个角点坐标
  - 归一化坐标系统（0.0-1.0）
  - 实时应用和重置功能

详细使用说明请参考 [FILTER_USAGE.md](FILTER_USAGE.md)

## 系统要求

### Windows
- Qt6（Core, Widgets模块）
- VLC播放器（需要安装到系统）
- CMake 3.16或更高版本
- C++17兼容的编译器（MSVC或MinGW）

### Linux
- Qt6开发包
- libvlc开发包（通过pkg-config）
- CMake 3.16或更高版本

### macOS
- Qt6
- VLC.app（安装在/Applications目录）
- CMake 3.16或更高版本

## 编译说明

### Windows

1. 安装Qt6和VLC播放器
2. vlc:https://download.videolan.org/pub/videolan/vlc/3.0.21/win64/
3. qt6:https://mirrors.tuna.tsinghua.edu.cn/qt/official_releases/online_installers/
4. 打开CMakeLists.txt，根据你的VLC安装路径调整VLC库路径
5. 使用CMake生成构建文件：
```bash
mkdir build
cd build
cmake .. -DCMAKE_PREFIX_PATH="C:/Qt/6.x.x/msvc2019_64"
cmake --build .
```

### Linux

安装依赖：
```bash
sudo apt-get install qt6-base-dev libvlc-dev cmake build-essential
```

编译：
```bash
mkdir build
cd build
cmake ..
cmake --build .
```

### macOS

```bash
brew install qt6 vlc cmake
mkdir build
cd build
cmake .. -DCMAKE_PREFIX_PATH=$(brew --prefix qt6)
cmake --build .
```

## 使用方法

### 基本播放
1. 运行编译后的可执行文件
2. 点击"打开文件"按钮选择视频文件
3. 使用播放、暂停、停止按钮控制播放
4. 拖动进度条可以跳转到指定位置

### 使用滤镜
1. 点击"滤镜"按钮打开滤镜面板
2. 在"四点几何校正"面板中调整四个角点坐标
3. 点击"应用校正"应用滤镜效果
4. 点击"重置"恢复默认设置

更多滤镜使用说明请参考 [FILTER_USAGE.md](FILTER_USAGE.md)

## 注意事项

- Windows系统下，VLC的DLL文件需要与可执行文件在同一目录或系统PATH中
- 如果遇到VLC库加载失败，请检查VLC是否正确安装
- 首次运行可能需要调整CMakeLists.txt中的VLC路径设置
- 四点几何校正滤镜需要VLC支持GLSL滤镜或OpenGL渲染（某些VLC版本可能不支持）
- 如果滤镜未立即生效，请尝试停止并重新播放视频

## 许可证

本项目仅供学习和演示使用。

