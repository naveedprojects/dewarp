#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <opencv2/opencv.hpp>
#include "dewarp_core.h"

class QCheckBox;

namespace dewarp {

class ImageCanvas;
class SliderPanel;

/**
 * Main application window.
 */
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override = default;

    /**
     * Load default grid.png image on startup.
     */
    void loadDefaultImage();

private slots:
    void onImageLoaded(const cv::Mat& image);
    void onParamsChanged(const QMap<QString, float>& params);
    void applyCorrection();
    void openImage();
    void saveImage();
    void showAbout();

private:
    void setupUi();
    void setupMenu();
    void setupStatusBar();
    void connectSignals();

    ImageCanvas* m_canvas;
    SliderPanel* m_sliderPanel;
    QCheckBox* m_gridCheckbox;

    DewarpEngine m_engine;
    cv::Mat m_currentImage;
    QTimer m_updateTimer;
};

} // namespace dewarp

#endif // MAIN_WINDOW_H
