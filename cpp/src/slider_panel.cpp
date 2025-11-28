#include "slider_panel.h"
#include "dewarp_core.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QFileDialog>
#include <QMessageBox>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QCoreApplication>

namespace dewarp {

// ParamSlider implementation

ParamSlider::ParamSlider(
    const QString& name,
    float minVal,
    float maxVal,
    float defaultVal,
    float step,
    QWidget* parent
)
    : QWidget(parent)
    , m_name(name)
    , m_minVal(minVal)
    , m_maxVal(maxVal)
    , m_step(step)
    , m_scale(static_cast<int>(1.0f / step))
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 5, 0, 5);
    layout->setSpacing(2);

    // Label
    QHBoxLayout* labelRow = new QHBoxLayout();
    QLabel* nameLabel = new QLabel(QString("<b>%1</b>").arg(name));
    labelRow->addWidget(nameLabel);
    labelRow->addStretch();
    layout->addLayout(labelRow);

    // Slider with value
    QHBoxLayout* sliderRow = new QHBoxLayout();
    sliderRow->setSpacing(10);

    m_slider = new QSlider(Qt::Horizontal);
    m_slider->setMinimum(static_cast<int>(minVal * m_scale));
    m_slider->setMaximum(static_cast<int>(maxVal * m_scale));
    m_slider->setValue(static_cast<int>(defaultVal * m_scale));
    connect(m_slider, &QSlider::valueChanged, this, &ParamSlider::onSliderChanged);
    sliderRow->addWidget(m_slider, 1);

    m_valueLabel = new QLabel(QString::number(defaultVal));
    m_valueLabel->setMinimumWidth(40);
    m_valueLabel->setStyleSheet("color: #4CAF50;");
    sliderRow->addWidget(m_valueLabel);

    layout->addLayout(sliderRow);
}

float ParamSlider::getValue() const {
    return static_cast<float>(m_slider->value()) / m_scale;
}

void ParamSlider::setValue(float value) {
    m_slider->blockSignals(true);
    m_slider->setValue(static_cast<int>(value * m_scale));
    m_valueLabel->setText(QString::number(value));
    m_slider->blockSignals(false);
}

void ParamSlider::onSliderChanged(int value) {
    float floatValue = static_cast<float>(value) / m_scale;
    m_valueLabel->setText(QString::number(floatValue));
    emit valueChanged(floatValue);
}

// SliderPanel implementation

SliderPanel::SliderPanel(QWidget* parent)
    : QWidget(parent)
{
    setupUi();
}

void SliderPanel::setupUi() {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(5);

    // Parameter display
    m_paramsLabel = new QLabel();
    m_paramsLabel->setWordWrap(true);
    m_paramsLabel->setStyleSheet(
        "QLabel {"
        "  background-color: #333;"
        "  padding: 8px;"
        "  border-radius: 4px;"
        "  font-family: monospace;"
        "}"
    );
    layout->addWidget(m_paramsLabel);

    // Instructions
    QLabel* instructions = new QLabel(
        "Drag a new image onto the canvas to load it.\n"
        "Right-click image to download.\n"
        "Use the sliders to adjust the correction."
    );
    instructions->setWordWrap(true);
    instructions->setStyleSheet("color: #888; margin: 10px 0;");
    layout->addWidget(instructions);

    // Sliders matching FisheyeGL
    struct SliderConfig {
        QString name;
        float minVal, maxVal, defaultVal, step;
    };

    std::vector<SliderConfig> configs = {
        {"Fx", 0.0f, 2.0f, 0.0f, 0.01f},
        {"Fy", 0.0f, 2.0f, 0.0f, 0.01f},
        {"a", 0.0f, 4.0f, 1.0f, 0.001f},
        {"b", 0.0f, 4.0f, 1.0f, 0.001f},
        {"scale", 0.0f, 20.0f, 1.5f, 0.001f},
    };

    for (const auto& config : configs) {
        ParamSlider* slider = new ParamSlider(
            config.name, config.minVal, config.maxVal,
            config.defaultVal, config.step
        );
        connect(slider, &ParamSlider::valueChanged,
                this, &SliderPanel::onParamChanged);
        m_sliders[config.name] = slider;
        layout->addWidget(slider);
    }

    layout->addStretch();

    // Presets
    QLabel* presetsLabel = new QLabel("<b>Presets</b>");
    layout->addWidget(presetsLabel);

    QHBoxLayout* presetRow = new QHBoxLayout();
    m_presetCombo = new QComboBox();
    for (const auto& name : getPresetNames()) {
        m_presetCombo->addItem(QString::fromStdString(name));
    }
    connect(m_presetCombo, &QComboBox::currentTextChanged,
            this, &SliderPanel::onPresetChanged);
    presetRow->addWidget(m_presetCombo);

    QPushButton* resetBtn = new QPushButton("Reset");
    connect(resetBtn, &QPushButton::clicked, this, &SliderPanel::onResetClicked);
    presetRow->addWidget(resetBtn);

    layout->addLayout(presetRow);

    // Export Script button
    layout->addSpacing(10);
    QPushButton* exportBtn = new QPushButton("Export Script");
    exportBtn->setStyleSheet(
        "QPushButton {"
        "  background-color: #4CAF50;"
        "  color: white;"
        "  font-weight: bold;"
        "  padding: 8px;"
        "}"
        "QPushButton:hover {"
        "  background-color: #66BB6A;"
        "}"
    );
    connect(exportBtn, &QPushButton::clicked, this, &SliderPanel::onExportClicked);
    layout->addWidget(exportBtn);

    updateParamsDisplay();
}

void SliderPanel::onParamChanged(float value) {
    Q_UNUSED(value);
    updateParamsDisplay();
    emit paramsChanged(getParams());
}

void SliderPanel::onPresetChanged(const QString& presetName) {
    LensParams params = getPreset(presetName.toStdString());
    QMap<QString, float> paramMap;
    paramMap["Fx"] = params.Fx;
    paramMap["Fy"] = params.Fy;
    paramMap["a"] = params.a;
    paramMap["b"] = params.b;
    paramMap["scale"] = params.scale;
    setParams(paramMap);
}

void SliderPanel::onResetClicked() {
    m_presetCombo->setCurrentText("default");
    onPresetChanged("default");
}

void SliderPanel::updateParamsDisplay() {
    QMap<QString, float> params = getParams();
    QString text = QString(
        "a: %1, b: %2, Fx: %3, Fy: %4, scale: %5"
    ).arg(params["a"], 0, 'f', 3)
     .arg(params["b"], 0, 'f', 3)
     .arg(params["Fx"], 0, 'f', 3)
     .arg(params["Fy"], 0, 'f', 3)
     .arg(params["scale"], 0, 'f', 3);
    m_paramsLabel->setText(text);
}

QMap<QString, float> SliderPanel::getParams() const {
    QMap<QString, float> params;
    for (auto it = m_sliders.begin(); it != m_sliders.end(); ++it) {
        params[it.key()] = it.value()->getValue();
    }
    return params;
}

void SliderPanel::setParams(const QMap<QString, float>& params) {
    for (auto it = params.begin(); it != params.end(); ++it) {
        if (m_sliders.contains(it.key())) {
            m_sliders[it.key()]->setValue(it.value());
        }
    }
    updateParamsDisplay();
    emit paramsChanged(getParams());
}

void SliderPanel::onExportClicked() {
    // Get application directory and create scripts folder
    QString appDir = QCoreApplication::applicationDirPath();
    // Go up from build/bin to cpp directory
    QDir scriptsDir(appDir + "/../../scripts");

    if (!scriptsDir.exists()) {
        scriptsDir.mkpath(".");
    }

    QString dirPath = scriptsDir.absolutePath();
    QMap<QString, float> params = getParams();

    // Write dewarp_script.cpp
    QString cppPath = dirPath + "/dewarp_script.cpp";
    QFile cppFile(cppPath);
    if (cppFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&cppFile);
        out << generateCppScript(params);
        cppFile.close();
    }

    // Write CMakeLists.txt
    QString cmakePath = dirPath + "/CMakeLists.txt";
    QFile cmakeFile(cmakePath);
    if (cmakeFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&cmakeFile);
        out << generateCMakeLists();
        cmakeFile.close();
    }

    QMessageBox::information(
        this, "Export Successful",
        QString("Files exported to:\n%1\n\n"
                "Files created:\n"
                "- dewarp_script.cpp\n"
                "- CMakeLists.txt\n\n"
                "Build instructions:\n"
                "  cd scripts\n"
                "  mkdir build && cd build\n"
                "  cmake ..\n"
                "  make\n\n"
                "Usage:\n"
                "  ./dewarp_script input.jpg output.jpg").arg(dirPath)
    );
}

QString SliderPanel::generateCppScript(const QMap<QString, float>& params) {
    return QString(R"(/**
 * Dewarp Script - Lens Distortion Removal
 *
 * Generated with current parameters:
 *   a=%1, b=%2, Fx=%3, Fy=%4, scale=%5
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
const float PARAM_A = %1f;
const float PARAM_B = %2f;
const float PARAM_FX = %3f;
const float PARAM_FY = %4f;
const float PARAM_SCALE = %5f;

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
)")
    .arg(params["a"], 0, 'f', 6)
    .arg(params["b"], 0, 'f', 6)
    .arg(params["Fx"], 0, 'f', 6)
    .arg(params["Fy"], 0, 'f', 6)
    .arg(params["scale"], 0, 'f', 6);
}

QString SliderPanel::generateCMakeLists() {
    return R"(cmake_minimum_required(VERSION 3.10)
project(dewarp_script)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find OpenCV
find_package(OpenCV REQUIRED)

add_executable(dewarp_script dewarp_script.cpp)
target_include_directories(dewarp_script PRIVATE ${OpenCV_INCLUDE_DIRS})
target_link_libraries(dewarp_script ${OpenCV_LIBS})
)";
}

} // namespace dewarp
