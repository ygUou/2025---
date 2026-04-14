#pragma once
/****************************************************************************
 *  ONNXInfer —— Qt + OpenCV 推理封装（带详细调试日志）
 *  - 支持 CPU / CUDA (需自行在 pro/CMake 中定义 ORT_CUDA_PROVIDER)
 *  - 输入:  任意 QImage
 *  - 输出:  伪彩色分割 QImage
 ***************************************************************************/

#include <QtCore/QString>
#include <QtGui/QImage>
#include <memory>
#include <vector>

// ---------------- 调试开关 ----------------
#ifndef ONNX_DEBUG_LOG
#define ONNX_DEBUG_LOG 1      // 设 0 可一键关闭所有调试输出
#endif
// -----------------------------------------

#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <onnxruntime_cxx_api.h>

class ONNXInfer {
public:
    ONNXInfer(const QString& modelPath,
              bool          useCUDA = true,
              int           inH     = 1224,
              int           inW     = 1024) noexcept;

    QImage run(const QImage& img,int &Statue) noexcept;
    bool   isLoaded() const noexcept { return loaded_; }

private:
    static void appendCUDAIfPossible(Ort::SessionOptions& so) noexcept;

private:
    QString                          modelPath_;
    int                              inH_{0}, inW_{0};
    bool                             loaded_{false};

    Ort::Env                         env_;
    Ort::SessionOptions              sessOpt_;
    std::unique_ptr<Ort::Session>    session_;
    Ort::MemoryInfo                  memInfo_;
    std::vector<std::string>         inputNames_;
    std::vector<std::string>         outputNames_;
};
