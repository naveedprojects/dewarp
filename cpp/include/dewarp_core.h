#ifndef DEWARP_CORE_H
#define DEWARP_CORE_H

#include <opencv2/opencv.hpp>
#include <string>
#include <map>
#include <vector>

namespace dewarp {

/**
 * Lens distortion parameters matching FisheyeGL defaults.
 */
struct LensParams {
    float a = 1.0f;       // 0 to 4, default 1.0
    float b = 1.0f;       // 0 to 4, default 1.0
    float Fx = 0.0f;      // 0 to 2, default 0.0
    float Fy = 0.0f;      // 0 to 2, default 0.0
    float scale = 1.5f;   // 0 to 20, default 1.5
};

/**
 * Engine for applying lens distortion correction.
 * Implements FisheyeGL fragment3.glfs shader algorithm.
 */
class DewarpEngine {
public:
    DewarpEngine();
    ~DewarpEngine() = default;

    void setParams(const LensParams& params);
    const LensParams& getParams() const { return m_params; }
    void setParam(const std::string& name, float value);

    cv::Mat apply(const cv::Mat& input);
    void invalidateMaps();

private:
    void buildMaps(int height, int width);

    LensParams m_params;
    cv::Mat m_mapX;
    cv::Mat m_mapY;
    cv::Size m_lastSize;
    bool m_mapsDirty;
};

LensParams getPreset(const std::string& name);
std::vector<std::string> getPresetNames();

} // namespace dewarp

#endif // DEWARP_CORE_H
