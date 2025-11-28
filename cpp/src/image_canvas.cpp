#include "image_canvas.h"
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QMenu>
#include <QAction>
#include <QFileDialog>
#include <QPainter>
#include <QUrl>

namespace dewarp {

ImageCanvas::ImageCanvas(QWidget* parent)
    : QLabel(parent)
    , m_showGrid(false)
    , m_gridSpacing(50)
{
    setMinimumSize(400, 300);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setAlignment(Qt::AlignCenter);
    setAcceptDrops(true);

    // Set initial text and style
    setText("Drag and drop an image here\nor use File > Open");
    setStyleSheet(
        "QLabel {"
        "  background-color: #2d2d2d;"
        "  border: 2px dashed #555;"
        "  color: #888;"
        "  font-size: 14px;"
        "}"
    );
}

void ImageCanvas::setImage(const cv::Mat& image) {
    m_displayImage = image.clone();
    updateDisplay();
}

void ImageCanvas::setOriginalImage(const cv::Mat& image) {
    m_originalImage = image.clone();
    emit imageLoaded(m_originalImage);
}

bool ImageCanvas::loadImage(const QString& filePath) {
    cv::Mat image = cv::imread(filePath.toStdString());
    if (!image.empty()) {
        m_originalImage = image;
        m_displayImage = image.clone();
        updateDisplay();
        emit imageLoaded(m_originalImage);
        return true;
    }
    return false;
}

void ImageCanvas::setShowGrid(bool show) {
    m_showGrid = show;
    updateDisplay();
}

void ImageCanvas::updateDisplay() {
    if (m_displayImage.empty()) {
        return;
    }

    // Convert BGR to RGB
    cv::Mat rgbImage;
    cv::cvtColor(m_displayImage, rgbImage, cv::COLOR_BGR2RGB);

    // Create QImage from cv::Mat
    QImage qimage(
        rgbImage.data,
        rgbImage.cols,
        rgbImage.rows,
        static_cast<int>(rgbImage.step),
        QImage::Format_RGB888
    );

    // Create pixmap
    QPixmap pixmap = QPixmap::fromImage(qimage.copy());

    // Draw grid if enabled
    if (m_showGrid) {
        pixmap = drawGrid(pixmap);
    }

    // Scale to fit while maintaining aspect ratio
    QPixmap scaled = pixmap.scaled(
        size(),
        Qt::KeepAspectRatio,
        Qt::SmoothTransformation
    );

    setPixmap(scaled);
    setStyleSheet("background-color: #2d2d2d; border: 1px solid #555;");
}

QPixmap ImageCanvas::drawGrid(const QPixmap& pixmap) {
    QPixmap result = pixmap;
    QPainter painter(&result);
    painter.setPen(QPen(Qt::red, 1, Qt::SolidLine));

    int w = result.width();
    int h = result.height();

    // Draw vertical lines
    for (int x = 0; x < w; x += m_gridSpacing) {
        painter.drawLine(x, 0, x, h);
    }

    // Draw horizontal lines
    for (int y = 0; y < h; y += m_gridSpacing) {
        painter.drawLine(0, y, w, y);
    }

    painter.end();
    return result;
}

void ImageCanvas::resizeEvent(QResizeEvent* event) {
    QLabel::resizeEvent(event);
    if (!m_displayImage.empty()) {
        updateDisplay();
    }
}

void ImageCanvas::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData()->hasUrls()) {
        for (const QUrl& url : event->mimeData()->urls()) {
            QString path = url.toLocalFile().toLower();
            if (path.endsWith(".png") || path.endsWith(".jpg") ||
                path.endsWith(".jpeg") || path.endsWith(".bmp") ||
                path.endsWith(".tiff") || path.endsWith(".tif")) {
                event->acceptProposedAction();
                setStyleSheet(
                    "QLabel {"
                    "  background-color: #3d3d3d;"
                    "  border: 2px dashed #4CAF50;"
                    "  color: #888;"
                    "}"
                );
                return;
            }
        }
    }
    event->ignore();
}

void ImageCanvas::dragLeaveEvent(QDragLeaveEvent* event) {
    Q_UNUSED(event);
    if (m_displayImage.empty()) {
        setStyleSheet(
            "QLabel {"
            "  background-color: #2d2d2d;"
            "  border: 2px dashed #555;"
            "  color: #888;"
            "}"
        );
    } else {
        setStyleSheet("background-color: #2d2d2d; border: 1px solid #555;");
    }
}

void ImageCanvas::dropEvent(QDropEvent* event) {
    const QMimeData* mimeData = event->mimeData();
    if (mimeData->hasUrls() && !mimeData->urls().isEmpty()) {
        QString filePath = mimeData->urls().first().toLocalFile();
        loadImage(filePath);
    }
    setStyleSheet("background-color: #2d2d2d; border: 1px solid #555;");
}

void ImageCanvas::contextMenuEvent(QContextMenuEvent* event) {
    if (m_displayImage.empty()) {
        return;
    }

    QMenu menu(this);
    QAction* saveAction = menu.addAction("Save Image...");
    connect(saveAction, &QAction::triggered, this, &ImageCanvas::saveImage);
    menu.exec(event->globalPos());
}

void ImageCanvas::saveImage() {
    if (m_displayImage.empty()) {
        return;
    }

    QString filePath = QFileDialog::getSaveFileName(
        this,
        "Save Image",
        "",
        "PNG Files (*.png);;JPEG Files (*.jpg *.jpeg);;All Files (*)"
    );

    if (!filePath.isEmpty()) {
        cv::imwrite(filePath.toStdString(), m_displayImage);
    }
}

} // namespace dewarp
