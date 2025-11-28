#ifndef IMAGE_CANVAS_H
#define IMAGE_CANVAS_H

#include <QLabel>
#include <QPixmap>
#include <opencv2/opencv.hpp>
#include <optional>

namespace dewarp {

/**
 * Widget for displaying images with grid overlay support.
 * Supports drag-and-drop for loading images.
 */
class ImageCanvas : public QLabel {
    Q_OBJECT

public:
    explicit ImageCanvas(QWidget* parent = nullptr);
    ~ImageCanvas() override = default;

    /**
     * Set the image to display.
     */
    void setImage(const cv::Mat& image);

    /**
     * Set the original (uncorrected) image.
     */
    void setOriginalImage(const cv::Mat& image);

    /**
     * Get the original image.
     */
    cv::Mat getOriginalImage() const { return m_originalImage; }

    /**
     * Get the currently displayed (corrected) image.
     */
    cv::Mat getDisplayImage() const { return m_displayImage; }

    /**
     * Load an image from file.
     */
    bool loadImage(const QString& filePath);

    /**
     * Toggle grid overlay.
     */
    void setShowGrid(bool show);

    /**
     * Check if grid is shown.
     */
    bool isGridShown() const { return m_showGrid; }

signals:
    /**
     * Emitted when a new image is loaded.
     */
    void imageLoaded(const cv::Mat& image);

protected:
    void resizeEvent(QResizeEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dragLeaveEvent(QDragLeaveEvent* event) override;
    void dropEvent(QDropEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;

private:
    void updateDisplay();
    QPixmap drawGrid(const QPixmap& pixmap);
    void saveImage();

    cv::Mat m_originalImage;
    cv::Mat m_displayImage;
    bool m_showGrid;
    int m_gridSpacing;
};

} // namespace dewarp

#endif // IMAGE_CANVAS_H
