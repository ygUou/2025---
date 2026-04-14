#include "onnx_infer.h"

#include <QtCore/QFileInfo>
#include <QtCore/QDebug>
#include <algorithm>          // max_element


#ifndef ORT_CUDA_PROVIDER
#define ORT_CUDA_PROVIDER 1       // 未定义时默认只跑 CPU
#endif

/* ---------- CUDA provider 附加 ---------- */
void ONNXInfer::appendCUDAIfPossible(Ort::SessionOptions& so) noexcept
{
#if ORT_CUDA_PROVIDER
    OrtStatus* status = OrtSessionOptionsAppendExecutionProvider_CUDA(so, 0);
    if (status) {
        qWarning() << "CUDA provider fail:" << Ort::GetApi().GetErrorMessage(status);
        Ort::GetApi().ReleaseStatus(status);
    }
#else
    Q_UNUSED(so);
#   if ONNX_DEBUG_LOG
    qWarning() << "[ONNX] 本构建不含 CUDA provider → 使用 CPU";
#   endif
#endif
}

/* ---------- 构造 ---------- */
ONNXInfer::ONNXInfer(const QString& modelPath,
                     bool           useCUDA,
                     int            inH,
                     int            inW) noexcept
    : modelPath_(QFileInfo(modelPath).absoluteFilePath()),
      inH_(inH), inW_(inW),
      env_(ORT_LOGGING_LEVEL_WARNING, "ONNXInfer"),
      memInfo_(Ort::MemoryInfo::CreateCpu(OrtArenaAllocator,
                                          OrtMemTypeDefault))
{
    // 在构造函数中替换
    QFileInfo fi(modelPath_);
    if (!(fi.exists() && fi.isFile())) {
        qWarning() << "[ONNX] 找不到模型文件:" << modelPath_;
        return;
    }

    try {
        sessOpt_.SetIntraOpNumThreads(20);
        sessOpt_.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
        if (useCUDA) appendCUDAIfPossible(sessOpt_);

        session_ = std::make_unique<Ort::Session>(
            env_, fi.absoluteFilePath().toStdWString().c_str(), sessOpt_);

        if (session_->GetInputCount() == 0 || session_->GetOutputCount() == 0)
            throw std::runtime_error("模型缺少 I/O 节点");

        Ort::AllocatorWithDefaultOptions alloc;
        inputNames_.emplace_back(
            session_->GetInputNameAllocated(0, alloc).get());
        outputNames_.emplace_back(
            session_->GetOutputNameAllocated(0, alloc).get());

        loaded_ = true;
        qDebug() << "[ONNX] 模型加载成功:" << modelPath_;
    }
    catch (const Ort::Exception& e) {
        qWarning() << "[ONNX] ORT 异常:" << e.what()
                   << " code=" << e.GetOrtErrorCode();
    }
    catch (const std::exception& e) {
        qWarning() << "[ONNX] 构造失败:" << e.what();
    }
}

/* ---------- 推理 ---------- */
QImage ONNXInfer::run(const QImage& img,int &Statue) noexcept
{
    if (!loaded_ || img.isNull()) {
#       if ONNX_DEBUG_LOG
            qWarning() << "[ONNX] run() called with invalid state/empty image";
#       endif
        return {};
    }

#   if ONNX_DEBUG_LOG
        qDebug() << "\n[ONNX] ==== NEW INFERENCE ====";
        qDebug() << "[ONNX] 输入 QImage:" << img.width() << "x" << img.height()
                 << "format=" << img.format()
                 << "bytesPerLine=" << img.bytesPerLine();
#   endif

    /* 1. 统一到 4 通道 QImage */
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
    QImage q32 = img.convertToFormat(QImage::Format_RGBA8888);
#else
    QImage q32 = img.convertToFormat(QImage::Format_ARGB32);
#endif
    const int minStep = q32.width() * 4;
    if (q32.bytesPerLine() < minStep) {
        qWarning() << "[ONNX] stride smaller than expected";
        return {};
    }

    /* 2. QImage → cv::Mat → RGB */
    cv::Mat rgba(q32.height(), q32.width(), CV_8UC4,
                 const_cast<uchar*>(q32.bits()),
                 q32.bytesPerLine());
    cv::Mat rgb;
    cv::cvtColor(rgba, rgb, cv::COLOR_RGBA2RGB);

#   if ONNX_DEBUG_LOG
        qDebug() << "[ONNX] rgba size:" << rgba.cols << "x" << rgba.rows
                 << " step=" << rgba.step;
#   endif

    /* 3. 预处理：resize + 归一化 */
    cv::Mat rs;
    cv::resize(rgb, rs, {inW_, inH_});
    rs.convertTo(rs, CV_32F, 1.f / 255.f);

#   if ONNX_DEBUG_LOG
        double mn, mx;
        cv::minMaxLoc(rs, &mn, &mx);
        qDebug() << "[ONNX] rs:" << rs.cols << "x" << rs.rows
                 << " range=" << mn << "~" << mx;
#   endif

    /* 4. NHWC → NCHW */
    std::vector<float> inBuf(3 * inH_ * inW_);
    std::vector<cv::Mat> ch{
        {inH_, inW_, CV_32F, inBuf.data() + 0 * inH_ * inW_},
        {inH_, inW_, CV_32F, inBuf.data() + 1 * inH_ * inW_},
        {inH_, inW_, CV_32F, inBuf.data() + 2 * inH_ * inW_}};
    cv::split(rs, ch);

    const std::array<int64_t, 4> shape{1, 3, inH_, inW_};
    Ort::Value tensor = Ort::Value::CreateTensor<float>(
        memInfo_, inBuf.data(), inBuf.size(), shape.data(), shape.size());

#   if ONNX_DEBUG_LOG
        qDebug() << "[ONNX] tensor shape:"
                 << shape[0] << shape[1] << shape[2] << shape[3];
        qDebug() << "[ONNX] inBuf[0..2] =" << inBuf[0] << inBuf[1] << inBuf[2];
#   endif

    /* 5. ONNX Runtime 推理 */
    const char* inName  = inputNames_[0].c_str();
    const char* outName = outputNames_[0].c_str();

    // 获取输入张量的类型信息
    auto inputTypeInfo = session_->GetInputTypeInfo(0);  // 0 是输入的索引

    // 获取张量的形状信息
    auto tensorInfo = inputTypeInfo.GetTensorTypeAndShapeInfo();
    auto inputShape = tensorInfo.GetShape();  // 获取输入张量的形状

    // 打印输入的形状
    qDebug() << "[ONNX] 输入张量形状: ";
    for (auto dim : inputShape) {
        qDebug() << dim;  // 输出每一维的大小
    }


    std::vector<Ort::Value> outs;
    try {
        outs = session_->Run(Ort::RunOptions{nullptr},
                             &inName, &tensor, 1,
                             &outName, 1);
    }
    catch (const Ort::Exception& e) {
        qWarning() << "[ONNX] Run() exception:" << e.what()
                   << " code=" << e.GetOrtErrorCode();
        return {};
    }

    if (outs.empty()) {
        qWarning() << "[ONNX] out is null";
        return {};
    }

    /* 6. 后处理 */
    Ort::Value& o = outs.front();
    const float* d = o.GetTensorData<float>();
    auto s = o.GetTensorTypeAndShapeInfo().GetShape();  // {1,C,H,W}
    const int C = static_cast<int>(s[1]);
    const int H = static_cast<int>(s[2]);
    const int W = static_cast<int>(s[3]);

#   if ONNX_DEBUG_LOG
        qDebug() << "[ONNX] 输出 shape:" << s[0] << s[1] << s[2] << s[3];
        qDebug() << "[ONNX] 输出前 5 个数:" << d[0] << d[1] << d[2] << d[3] << d[4];
#   endif

    std::vector<uint8_t> cls(H * W);
    for (int i = 0; i < H * W; ++i) {
        float best = d[i];
        int   id   = 0;
        for (int c = 1; c < C; ++c) {
            float v = d[c * H * W + i];
            if (v > best) { best = v; id = c; }
        }
        cls[i] = static_cast<uint8_t>(id);
    }

    /* 调色板：0=黑，1=红，其余回退 0 */
    static const cv::Vec3b pal[] = { {0,0,0}, {0,0,255} };   // BGR
#   if ONNX_DEBUG_LOG
        auto maxId = *std::max_element(cls.begin(), cls.end());
        qDebug() << "[ONNX] max class id =" << maxId
                 << " palette size =" << (sizeof(pal)/sizeof(pal[0]));
#   endif

    cv::Mat seg(H, W, CV_8UC3);
    Statue = -1;
    try {
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x) {
                uint8_t id = cls[y * W + x];
                seg.at<cv::Vec3b>(y, x) = pal[id < 2 ? id : 0];
                if (id == 1) Statue = 1;
            }
    }
    catch (const std::exception& e) {
        qWarning() << "[ONNX] seg fill exception:" << e.what();
        return {};
    }

    /* 伪彩色融合 */
    cv::Mat rgbS;  cv::resize(rgb, rgbS, {W, H});
    cv::Mat blend; cv::addWeighted(rgbS, 0.6, seg, 0.4, 0, blend);

    /* 7. cv::Mat → QImage */
    cv::cvtColor(blend, blend, cv::COLOR_BGR2RGB);
#   if ONNX_DEBUG_LOG
        qDebug() << "[ONNX] 输出 QImage:" << blend.cols << "x" << blend.rows;
        qDebug() << "[ONNX] ==== END INFERENCE ====\n";
#   endif
    return QImage(blend.data, blend.cols, blend.rows, blend.step,
                  QImage::Format_RGB888).copy();
}
