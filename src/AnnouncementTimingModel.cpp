// Adapted from the course ONNXModel example, with additional output validation.
#include "AnnouncementTimingModel.h"

#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace fre {
namespace {

const Ort::SessionOptions& configureSession(Ort::SessionOptions& options) {
    options.SetIntraOpNumThreads(1);
    options.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_EXTENDED);
    return options;
}

} // namespace

AnnouncementTimingModel::AnnouncementTimingModel(const std::string& modelPath)
    : env(ORT_LOGGING_LEVEL_WARNING, "announcement-timing"),
      session(env, modelPath.c_str(), configureSession(sessionOptions)) {}

TimingPrediction AnnouncementTimingModel::predict(const std::string& ticker) {
    Ort::AllocatorWithDefaultOptions allocator;
    const int64_t shape[] = {1, 1};
    Ort::Value input = Ort::Value::CreateTensor(
        allocator, shape, 2, ONNX_TENSOR_ELEMENT_DATA_TYPE_STRING);
    const char* inputStrings[] = {ticker.c_str()};
    input.FillStringTensor(inputStrings, 1);

    const char* inputNames[] = {"ticker"};
    const char* outputNames[] = {"label", "probabilities"};
    std::vector<Ort::Value> outputs = session.Run(
        Ort::RunOptions(nullptr), inputNames, &input, 1, outputNames, 2);
    if (outputs.size() != 2 || !outputs[0].IsTensor() || !outputs[1].IsTensor())
        throw std::runtime_error("Unexpected ONNX timing-model output.");

    // Check tensor types and sizes before reading model outputs.
    const auto labelInfo = outputs[0].GetTensorTypeAndShapeInfo();
    const auto probabilityInfo = outputs[1].GetTensorTypeAndShapeInfo();
    if (labelInfo.GetElementType() != ONNX_TENSOR_ELEMENT_DATA_TYPE_INT64 ||
        labelInfo.GetElementCount() != 1 ||
        probabilityInfo.GetElementType() != ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT ||
        probabilityInfo.GetElementCount() != 2)
        throw std::runtime_error("Invalid timing-model tensor type or shape.");

    const int64_t label = outputs[0].GetTensorData<int64_t>()[0];
    if (label != 0 && label != 1)
        throw std::runtime_error("ONNX timing model returned an invalid class label.");
    const float* probabilities = outputs[1].GetTensorData<float>();
    for (int i = 0; i < 2; ++i) {
        if (!std::isfinite(probabilities[i]) || probabilities[i] < 0.0f || probabilities[i] > 1.0f)
            throw std::runtime_error("Invalid timing-model probabilities.");
    }
    if (std::abs(probabilities[0] + probabilities[1] - 1.0f) > 1e-4)
        throw std::runtime_error("Timing-model probabilities must sum to one.");

    return {label == 1 ? "AfterMarket" : "BeforeMarket", probabilities[label]};
}

} // namespace fre
