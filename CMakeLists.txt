cmake_minimum_required(VERSION 3.16)
project(VLCPlayer VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# MSVC compiler options
if(MSVC)
    add_compile_options(/Zc:__cplusplus /permissive-)
endif()

# Qt6 configuration
set(Qt6_DIR "D:/Softwares/QT6/6.10.0/msvc2022_64/lib/cmake/Qt6")
find_package(Qt6 REQUIRED COMPONENTS Core Widgets)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# VLC SDK configuration
set(VLC_SDK_PATH "D:/Softwares/vlc-3.0.21/sdk")
set(VLC_INCLUDE_DIR "${VLC_SDK_PATH}/include")
set(VLC_LIB_DIR "${VLC_SDK_PATH}/lib")

# Source files
set(SOURCES
    main.cpp
    MainWindow.cpp
    FilterManager.cpp
    VideoControl.cpp
)

set(HEADERS
    MainWindow.h
    FilterManager.h
    VideoControl.h
)

# Create executable (Windows subsystem to hide console window)
if(WIN32)
    add_executable(${PROJECT_NAME} WIN32 ${SOURCES} ${HEADERS})
else()
    add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})
endif()

# Link libraries
target_include_directories(${PROJECT_NAME} PRIVATE ${VLC_INCLUDE_DIR})
target_link_libraries(${PROJECT_NAME} Qt6::Core Qt6::Widgets)

# Windows-specific configuration
if(WIN32)
    # Find and link VLC libraries
    find_library(VLC_LIB NAMES libvlc vlc libvlc.lib vlc.lib
        PATHS "${VLC_LIB_DIR}" NO_DEFAULT_PATH)
    find_library(VLCCORE_LIB NAMES libvlccore vlccore libvlccore.lib vlccore.lib
        PATHS "${VLC_LIB_DIR}" NO_DEFAULT_PATH)
    
    if(NOT VLC_LIB)
        message(FATAL_ERROR "VLC library not found! Check VLC_SDK_PATH: ${VLC_SDK_PATH}")
    endif()
    
    target_link_libraries(${PROJECT_NAME} ${VLC_LIB})
    if(VLCCORE_LIB)
        target_link_libraries(${PROJECT_NAME} ${VLCCORE_LIB})
    endif()
    
    # Deploy Qt dependencies
    get_target_property(QT_QMAKE_EXECUTABLE Qt6::qmake IMPORTED_LOCATION)
    get_filename_component(QT_BIN_DIR ${QT_QMAKE_EXECUTABLE} DIRECTORY)
    set(QT_WINDEPLOYQT "${QT_BIN_DIR}/windeployqt.exe")
    
    if(EXISTS "${QT_WINDEPLOYQT}")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND "${QT_WINDEPLOYQT}" "$<TARGET_FILE:${PROJECT_NAME}>"
            COMMENT "Deploying Qt dependencies...")
    else()
        # Fallback: manually copy Qt DLLs
        foreach(QT_DLL Qt6Core Qt6Widgets Qt6Gui)
            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${QT_BIN_DIR}/${QT_DLL}.dll"
                $<TARGET_FILE_DIR:${PROJECT_NAME}>)
        endforeach()
        
        # Copy platforms plugin
        if(EXISTS "${QT_BIN_DIR}/../plugins/platforms/qwindows.dll")
            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E make_directory
                $<TARGET_FILE_DIR:${PROJECT_NAME}>/platforms
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${QT_BIN_DIR}/../plugins/platforms/qwindows.dll"
                $<TARGET_FILE_DIR:${PROJECT_NAME}>/platforms/)
        endif()
    endif()
    
    # Deploy VLC runtime files
    get_filename_component(VLC_ROOT_DIR "${VLC_SDK_PATH}" DIRECTORY)
    set(VLC_PLUGINS_DIR "${VLC_ROOT_DIR}/plugins")
    
    if(EXISTS "${VLC_ROOT_DIR}")
        # Copy VLC core DLLs
        foreach(VLC_DLL libvlc libvlccore)
            if(EXISTS "${VLC_ROOT_DIR}/${VLC_DLL}.dll")
                add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${VLC_ROOT_DIR}/${VLC_DLL}.dll"
                    $<TARGET_FILE_DIR:${PROJECT_NAME}>)
            endif()
        endforeach()
        
        # Copy VLC plugins
        if(EXISTS "${VLC_PLUGINS_DIR}")
            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${VLC_PLUGINS_DIR}"
                $<TARGET_FILE_DIR:${PROJECT_NAME}>/plugins)
        endif()
    endif()
endif()

# Linux-specific configuration
if(UNIX AND NOT APPLE)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(VLC REQUIRED libvlc)
    target_include_directories(${PROJECT_NAME} PRIVATE ${VLC_INCLUDE_DIRS})
    target_link_libraries(${PROJECT_NAME} ${VLC_LIBRARIES})
    target_compile_options(${PROJECT_NAME} PRIVATE ${VLC_CFLAGS_OTHER})
endif()

# macOS-specific configuration
if(APPLE)
    find_library(VLC_LIB libvlc PATHS /Applications/VLC.app/Contents/MacOS/lib)
    if(VLC_LIB)
        target_link_libraries(${PROJECT_NAME} ${VLC_LIB})
    endif()
endif()
