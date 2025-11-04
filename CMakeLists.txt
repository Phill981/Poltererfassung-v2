cmake_minimum_required(VERSION 3.16)
project(WoodVisionApp VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

if(APPLE)
    file(GLOB HOMEBREW_QT5_DIRS "/opt/homebrew/Cellar/qt@5/*/lib/cmake/Qt5")
    list(SORT HOMEBREW_QT5_DIRS)
    list(REVERSE HOMEBREW_QT5_DIRS)
    
    if(HOMEBREW_QT5_DIRS AND NOT CMAKE_PREFIX_PATH)
        list(GET HOMEBREW_QT5_DIRS 0 LATEST_QT5_DIR)
        get_filename_component(QT_ROOT "${LATEST_QT5_DIR}/../../../" ABSOLUTE)
        message(STATUS "Found Qt5 in Homebrew: ${QT_ROOT}")
        set(CMAKE_PREFIX_PATH "${QT_ROOT}" CACHE PATH "")
    endif()
    
    file(GLOB HOMEBREW_OPENCV_DIRS "/opt/homebrew/Cellar/opencv/*/lib/cmake/opencv4")
    list(SORT HOMEBREW_OPENCV_DIRS)
    list(REVERSE HOMEBREW_OPENCV_DIRS)
    
    if(HOMEBREW_OPENCV_DIRS)
        list(GET HOMEBREW_OPENCV_DIRS 0 LATEST_OPENCV_DIR)
        message(STATUS "Found OpenCV in Homebrew: ${LATEST_OPENCV_DIR}")
        set(OpenCV_DIR "${LATEST_OPENCV_DIR}" CACHE PATH "")
    endif()
endif()

find_package(Qt5 REQUIRED COMPONENTS Core Gui Widgets Quick QuickWidgets Concurrent Sql)
find_package(OpenCV REQUIRED)

include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${OpenCV_INCLUDE_DIRS}
)

set(QML_SOURCES
    src/Settings.qml
)

set(RESOURCES
    assets.qrc
)

set(SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/CameraManager.cpp
    src/ImageStitcher.cpp
    src/WoodDetector.cpp
    src/DetectionHyperparameters.cpp
    src/ConfigManager.cpp
    src/IconProvider.cpp
    src/IconProvider_buttons.cpp
    src/CustomControls.cpp
    src/LoadingWidget.cpp
    src/ActivationWidget.cpp
    src/DashboardWidget.cpp
    src/ScanWidget.cpp
    src/HistoryWidget.cpp
    src/SettingsWidget.cpp
    src/NotificationWidget.cpp
    src/ScanDataStructure.cpp
    src/DatabaseManager.cpp
    ${RESOURCES}
)

set(HEADERS
    include/MainWindow.h
    include/CameraManager.h
    include/ImageStitcher.h
    include/WoodDetector.h
    include/DetectionHyperparameters.h
    include/ConfigManager.h
    include/IconProvider.h
    include/CustomControls.h
    include/LoadingWidget.h
    include/ActivationWidget.h
    include/DashboardWidget.h
    include/ScanWidget.h
    include/HistoryWidget.h
    include/SettingsWidget.h
    include/NotificationWidget.h
    include/ScanDataStructure.h
    include/DatabaseManager.h
)

add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS} ${QML_SOURCES})

target_link_libraries(${PROJECT_NAME}
    Qt5::Core
    Qt5::Gui
    Qt5::Widgets
    Qt5::Quick
    Qt5::QuickWidgets
    Qt5::Concurrent
    Qt5::Sql
    ${OpenCV_LIBS}
)

install(TARGETS ${PROJECT_NAME} DESTINATION bin)
install(FILES config.json DESTINATION bin)
install(DIRECTORY assets DESTINATION bin)