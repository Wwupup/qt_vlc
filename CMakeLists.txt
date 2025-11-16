cmake_minimum_required(VERSION 3.16)
project(VLCPlayer VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# MSVC编译器需要特殊选项来支持C++17
if(MSVC)
    # 启用C++17标准支持
    add_compile_options(/Zc:__cplusplus)
    # Qt6要求使用/permissive-选项
    add_compile_options(/permissive-)
endif()

# 查找Qt6
set(Qt6_DIR "D:/Softwares/QT6/6.10.0/msvc2022_64/lib/cmake/Qt6")
find_package(Qt6 REQUIRED COMPONENTS Core Widgets)

# 设置Qt自动处理MOC、UIC、RCC
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# 查找VLC
set(VLC_SDK_PATH "D:/Softwares/vlc-3.0.21/sdk")

# 设置VLC包含目录和库目录
# VLC SDK目录结构通常是: sdk/include 和 sdk/lib
set(VLC_INCLUDE_DIR "${VLC_SDK_PATH}/include")
set(VLC_LIB_DIR "${VLC_SDK_PATH}/lib")

# 验证路径是否存在
if(NOT EXISTS "${VLC_INCLUDE_DIR}")
    message(WARNING "VLC包含目录不存在: ${VLC_INCLUDE_DIR}")
endif()

if(NOT EXISTS "${VLC_LIB_DIR}")
    message(WARNING "VLC库目录不存在: ${VLC_LIB_DIR}")
endif()

message(STATUS "VLC SDK路径: ${VLC_SDK_PATH}")
message(STATUS "VLC包含目录: ${VLC_INCLUDE_DIR}")
message(STATUS "VLC库目录: ${VLC_LIB_DIR}")

# 包含目录
include_directories(${CMAKE_CURRENT_SOURCE_DIR})
include_directories(${VLC_INCLUDE_DIR})

# 源文件
set(SOURCES
    main.cpp
    MainWindow.cpp
    FilterManager.cpp
)

set(HEADERS
    MainWindow.h
    FilterManager.h
)

# 创建可执行文件
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# 链接Qt库
target_link_libraries(${PROJECT_NAME}
    Qt6::Core
    Qt6::Widgets
)

# Windows下自动复制Qt DLL到输出目录
if(WIN32)
    # 获取Qt的bin目录
    get_target_property(QT_QMAKE_EXECUTABLE Qt6::qmake IMPORTED_LOCATION)
    get_filename_component(QT_WINDEPLOYQT_EXECUTABLE ${QT_QMAKE_EXECUTABLE} DIRECTORY)
    set(QT_WINDEPLOYQT_EXECUTABLE "${QT_WINDEPLOYQT_EXECUTABLE}/windeployqt.exe")
    
    # 如果windeployqt存在，使用它来自动部署Qt依赖
    if(EXISTS "${QT_WINDEPLOYQT_EXECUTABLE}")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND "${QT_WINDEPLOYQT_EXECUTABLE}"
            "$<TARGET_FILE:${PROJECT_NAME}>"
            COMMENT "部署Qt依赖库..."
        )
        message(STATUS "将使用windeployqt自动部署Qt DLL")
    else()
        # 如果windeployqt不存在，手动复制必要的DLL
        message(WARNING "未找到windeployqt，将尝试手动复制Qt DLL")
        
        # 获取Qt的bin目录
        get_target_property(QT_BIN_DIR Qt6::qmake IMPORTED_LOCATION)
        get_filename_component(QT_BIN_DIR ${QT_BIN_DIR} DIRECTORY)
        
        # 复制核心Qt DLL
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${QT_BIN_DIR}/Qt6Core.dll"
            $<TARGET_FILE_DIR:${PROJECT_NAME}>
            COMMENT "复制Qt6Core.dll..."
        )
        
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${QT_BIN_DIR}/Qt6Widgets.dll"
            $<TARGET_FILE_DIR:${PROJECT_NAME}>
            COMMENT "复制Qt6Widgets.dll..."
        )
        
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${QT_BIN_DIR}/Qt6Gui.dll"
            $<TARGET_FILE_DIR:${PROJECT_NAME}>
            COMMENT "复制Qt6Gui.dll..."
        )
        
        # 复制platforms插件目录
        if(EXISTS "${QT_BIN_DIR}/../plugins/platforms")
            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E make_directory
                $<TARGET_FILE_DIR:${PROJECT_NAME}>/platforms
                COMMENT "创建platforms目录..."
            )
            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${QT_BIN_DIR}/../plugins/platforms/qwindows.dll"
                $<TARGET_FILE_DIR:${PROJECT_NAME}>/platforms/
                COMMENT "复制qwindows.dll..."
            )
        endif()
    endif()
endif()

# Windows特定设置
if(WIN32)
    # 查找VLC库文件（Windows下查找.lib导入库文件）
    find_library(VLC_LIB
        NAMES libvlc vlc libvlc.lib vlc.lib
        PATHS
            "${VLC_LIB_DIR}"
        NO_DEFAULT_PATH
    )
    
    find_library(VLCCORE_LIB
        NAMES libvlccore vlccore libvlccore.lib vlccore.lib
        PATHS
            "${VLC_LIB_DIR}"
        NO_DEFAULT_PATH
    )
    
    if(VLC_LIB)
        target_link_libraries(${PROJECT_NAME} ${VLC_LIB})
        message(STATUS "找到VLC库: ${VLC_LIB}")
    else()
        message(FATAL_ERROR "未找到VLC库！请检查VLC_SDK_PATH设置: ${VLC_SDK_PATH}")
    endif()
    
    if(VLCCORE_LIB)
        target_link_libraries(${PROJECT_NAME} ${VLCCORE_LIB})
        message(STATUS "找到VLC Core库: ${VLCCORE_LIB}")
    endif()
    
    # 复制VLC DLL到输出目录
    # VLC运行时DLL通常在VLC安装目录的根目录，而不是SDK目录
    # 尝试从SDK路径的上级目录查找VLC安装目录
    get_filename_component(VLC_ROOT_DIR "${VLC_SDK_PATH}" DIRECTORY)
    set(VLC_PLUGINS_DIR "${VLC_ROOT_DIR}/plugins")
    
    if(EXISTS "${VLC_ROOT_DIR}")
        # 复制必要的VLC DLL文件
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory
            $<TARGET_FILE_DIR:${PROJECT_NAME}>/vlc
            COMMENT "创建VLC目录..."
        )
        
        # 复制所有VLC核心DLL文件
        # 这些DLL是VLC运行所必需的
        set(VLC_CORE_DLLS
            libvlc.dll
            libvlccore.dll
        )
        
        foreach(dll_name ${VLC_CORE_DLLS})
            if(EXISTS "${VLC_ROOT_DIR}/${dll_name}")
                add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${VLC_ROOT_DIR}/${dll_name}"
                    $<TARGET_FILE_DIR:${PROJECT_NAME}>
                    COMMENT "复制${dll_name}..."
                )
            else()
                message(WARNING "VLC DLL not found: ${VLC_ROOT_DIR}/${dll_name}")
            endif()
        endforeach()
        
        # 复制VLC可能依赖的其他DLL（通常在根目录）
        # 这些DLL可能包括libgcc, libstdc++, libwinpthread等（MinGW版本）
        # 或者msvcp, msvcr等（MSVC版本）
        file(GLOB VLC_EXTRA_DLLS "${VLC_ROOT_DIR}/*.dll")
        foreach(dll ${VLC_EXTRA_DLLS})
            get_filename_component(dll_name ${dll} NAME)
            # 只复制可能需要的依赖DLL，排除已经复制的核心DLL
            if(NOT dll_name MATCHES "^(libvlc|libvlccore)\\.dll$")
                # 复制MinGW相关的DLL
                if(dll_name MATCHES "^(libgcc|libstdc|libwinpthread|libssp).*\\.dll$")
                    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${dll}"
                        $<TARGET_FILE_DIR:${PROJECT_NAME}>
                        COMMENT "复制依赖${dll_name}..."
                    )
                endif()
            endif()
        endforeach()
        
        # 复制plugins目录（如果存在）
        if(EXISTS "${VLC_PLUGINS_DIR}")
            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${VLC_PLUGINS_DIR}"
                $<TARGET_FILE_DIR:${PROJECT_NAME}>/plugins
                COMMENT "复制VLC插件..."
            )
        endif()
        
        message(STATUS "VLC根目录: ${VLC_ROOT_DIR}")
        message(STATUS "将复制VLC运行时文件")
    else()
        message(WARNING "VLC根目录不存在: ${VLC_ROOT_DIR}，无法复制DLL文件")
        message(WARNING "请手动将VLC的DLL文件复制到可执行文件目录")
    endif()
endif()

# Linux特定设置
if(UNIX AND NOT APPLE)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(VLC REQUIRED libvlc)
    target_include_directories(${PROJECT_NAME} PRIVATE ${VLC_INCLUDE_DIRS})
    target_link_libraries(${PROJECT_NAME} ${VLC_LIBRARIES})
    target_compile_options(${PROJECT_NAME} PRIVATE ${VLC_CFLAGS_OTHER})
endif()

# macOS特定设置
if(APPLE)
    find_library(VLC_LIB libvlc PATHS /Applications/VLC.app/Contents/MacOS/lib)
    if(VLC_LIB)
        target_link_libraries(${PROJECT_NAME} ${VLC_LIB})
    endif()
endif()

