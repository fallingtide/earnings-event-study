#pragma once

#include <onnxruntime_cxx_api.h>
#include <string>

namespace fre {

struct TimingPrediction {
    std::string predictedReportTime;
    double confidenceProbability;
};

class AnnouncementTimingModel {
public:
    explicit AnnouncementTimingModel(const std::string& modelPath);
    TimingPrediction predict(const std::string& ticker);

private:
    Ort::Env env;
    Ort::SessionOptions sessionOptions;
    Ort::Session session;
};

} // namespace fre
