#include "dewarp_core.h"
#include <cmath>

namespace dewarp {

// Preset configurations
static const std::map<std::string, LensParams> PRESETS = {
    {"default", LensParams{}},
    {"mobius_action_cam", LensParams{1.048f, 1.059f, 0.09f, 0.22f, 1.087f}},
    {"gopro_alternative", LensParams{1.0f, 1.0f, 0.16f, 0.16f, 1.087f}},
};

DewarpEngine::DewarpEngine()
    : m_params{}
    , m_lastSize(0, 0)
    , m_mapsDirty(true)
{
}

void DewarpEngine::setParams(const LensParams& params) {
    m_params = params;
    m_mapsDirty = true;
}

void DewarpEngine::setParam(const std::string& name, float value) {
    if (name == "a") m_params.a = value;
    else if (name == "b") m_params.b = value;
    else if (name == "Fx") m_params.Fx = value;
    else if (name == "Fy") m_params.Fy = value;
    else if (name == "scale") m_params.scale = value;
    m_mapsDirty = true;
}

void DewarpEngine::buildMaps(int height, int width) {
    if (!m_mapsDirty && m_lastSize == cv::Size(width, height)) {
        return;
    }

    m_mapX.create(height, width, CV_32F);
    m_mapY.create(height, width, CV_32F);

    const float scale = m_params.scale;
    const float Fx = m_params.Fx;
    const float Fy = m_params.Fy;
    const float a = m_params.a;
    const float b = m_params.b;

    // Build maps using FisheyeGL fragment3.glfs algorithm exactly
    for (int y = 0; y < height; y++) {
        float* mapX_row = m_mapX.ptr<float>(y);
        float* mapY_row = m_mapY.ptr<float>(y);

        // Normalized y coordinate (-1 to 1)
        const float yn = (2.0f * y / (height - 1)) - 1.0f;

        for (int x = 0; x < width; x++) {
            // Normalized x coordinate (-1 to 1)
            const float xn = (2.0f * x / (width - 1)) - 1.0f;

            // Apply distortion formula from fragment3.glfs:
            // vMapping.x = x + ((y^2/scale) * x/scale) * (-Fx)
            // vMapping.y = y + ((x^2/scale) * y/scale) * (-Fy)
            float map_x = xn + ((yn * yn / scale) * (xn / scale)) * (-Fx);
            float map_y = yn + ((xn * xn / scale) * (yn / scale)) * (-Fy);

            // vMapping = vMapping * uLensS.xy (multiply by a, b)
            map_x *= a;
            map_y *= b;

            // GLCoord2TextureCoord(vMapping/scale):
            // return glCoord * vec2(1.0, -1.0) / 2.0 + vec2(0.5, 0.5)
            map_x /= scale;
            map_y /= scale;

            // Convert to texture coordinates (0 to 1)
            float tex_x = map_x * 0.5f + 0.5f;
            float tex_y = map_y * (-0.5f) + 0.5f;  // Y is flipped in GL

            // Convert to pixel coordinates
            mapX_row[x] = tex_x * (width - 1);
            mapY_row[x] = tex_y * (height - 1);
        }
    }

    m_lastSize = cv::Size(width, height);
    m_mapsDirty = false;
}

cv::Mat DewarpEngine::apply(const cv::Mat& input) {
    if (input.empty()) {
        return input;
    }

    buildMaps(input.rows, input.cols);

    cv::Mat output;
    cv::remap(input, output, m_mapX, m_mapY,
              cv::INTER_LINEAR, cv::BORDER_CONSTANT, cv::Scalar(0, 0, 0));

    return output;
}

void DewarpEngine::invalidateMaps() {
    m_mapsDirty = true;
}

LensParams getPreset(const std::string& name) {
    auto it = PRESETS.find(name);
    if (it != PRESETS.end()) {
        return it->second;
    }
    return LensParams{};
}

std::vector<std::string> getPresetNames() {
    std::vector<std::string> names;
    for (const auto& pair : PRESETS) {
        names.push_back(pair.first);
    }
    return names;
}

} // namespace dewarp
