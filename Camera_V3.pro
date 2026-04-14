QT       += core gui
QT       += concurrent

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11

# The following define makes your compiler emit warnings if you use
# any Qt feature that has been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    Calculate_4Images.cpp \
    main.cpp \
    mainwindow.cpp \
    onnx_infer.cpp

HEADERS += \
    Calculate_4Images.h \
    Data.h \
    mainwindow.h \
    onnx_infer.h

FORMS += \
    mainwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

# === ✅ OpenCV 配置（MSVC 版本） ===
INCLUDEPATH += D:/opencv4100/opencv/build/include \
               D:/opencv4100/opencv/build/include/opencv2

LIBS += -LD:/opencv4100/opencv/build/x64/vc16/lib \
        -lopencv_world4100     # 或 Debug 模式下：-lopencv_world4100d


# === ✅ ONNX Runtime 配置 ===
INCLUDEPATH += D:/ONNX_Runtime/onnxruntime-win-x64-gpu-1.17.0/include
LIBS += -LD:/ONNX_Runtime/onnxruntime-win-x64-gpu-1.17.0/lib \
        -lonnxruntime

# === ✅ 大恒相机相关库配置 ===
#1.配置库文件
LIBS += -LD:\GalaxySDK\GalaxySDK\Development\C++SDK\lib\x64
        -lGxIAPICPPEx
#2.配置头文件
INCLUDEPATH += D:/GalaxySDK/GalaxySDK/Development/C++SDK/inc

RESOURCES += \
    Resources.qrc


