/**
 * Dewarp Script - Lens Distortion Removal
 *
 * Generated with current parameters:
 *   a=1.000000, b=1.000000, Fx=0.000000, Fy=1.100000, scale=1.499499
 *
 * Build:
 *   mkdir build && cd build && cmake .. && make
 *
 * Usage:
 *   ./dewarp_script <input_image> [output_image]
 */

#include <opencv2/opencv.hpp>
#include <iostream>
#include <string>
#include <cmath>

// Lens distortion parameters (configured in Dewarp GUI)
const float PARAM_A = 1.000000f;
const float PARAM_B = 1.000000f;
const float PARAM_FX = 0.000000f;
const float PARAM_FY = 1.100000f;
const float PARAM_SCALE = 1.499499f;

/**
 * Apply lens distortion correction using the configured parameters.
 * This implements the FisheyeGL fragment3.glfs shader algorithm.
 */
cv::Mat applyCorrection(const cv::Mat& input) {
    if (input.empty()) {
        return input;
    }

    int height = input.rows;
    int width = input.cols;

    cv::Mat mapX(height, width, CV_32F);
    cv::Mat mapY(height, width, CV_32F);

    float scale = PARAM_SCALE;
    float Fx = PARAM_FX;
    float Fy = PARAM_FY;
    float a = PARAM_A;
    float b = PARAM_B;

    // Build remap tables using FisheyeGL fragment3.glfs algorithm
    for (int y = 0; y < height; y++) {
        float* mapX_row = mapX.ptr<float>(y);
        float* mapY_row = mapY.ptr<float>(y);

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

    cv::Mat output;
    cv::remap(input, output, mapX, mapY,
              cv::INTER_LINEAR, cv::BORDER_CONSTANT, cv::Scalar(0, 0, 0));

    return output;
}

/**
 * Apply lens distortion correction to an image file.
 */
cv::Mat dewarpImage(const std::string& inputPath, const std::string& outputPath = "") {
    cv::Mat image = cv::imread(inputPath);
    if (image.empty()) {
        throw std::runtime_error("Could not read image: " + inputPath);
    }

    cv::Mat corrected = applyCorrection(image);

    if (!outputPath.empty()) {
        cv::imwrite(outputPath, corrected);
        std::cout << "Saved corrected image to: " << outputPath << std::endl;
    }

    return corrected;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "Usage: " << argv[0] << " <input_image> [output_image]" << std::endl;
        std::cout << "\nExample:" << std::endl;
        std::cout << "  " << argv[0] << " photo.jpg corrected.jpg" << std::endl;
        return 1;
    }

    std::string inputFile = argv[1];
    std::string outputFile;

    if (argc > 2) {
        outputFile = argv[2];
    } else {
        // Generate output filename
        size_t dotPos = inputFile.rfind('.');
        if (dotPos != std::string::npos) {
            outputFile = inputFile.substr(0, dotPos) + "_corrected" + inputFile.substr(dotPos);
        } else {
            outputFile = inputFile + "_corrected";
        }
    }

    try {
        cv::Mat result = dewarpImage(inputFile, outputFile);
        std::cout << "Correction applied. Output size: " << result.cols << "x" << result.rows << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
