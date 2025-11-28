#include "main_window.h"
#include "image_canvas.h"
#include "slider_panel.h"

#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QStatusBar>
#include <QFileDialog>
#include <QMessageBox>
#include <QSplitter>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QCheckBox>
#include <QFile>
#include <QFileInfo>
#include <QDir>

namespace dewarp {

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("Dewarp - Lens Distortion Removal");
    setMinimumSize(800, 500);
    resize(1000, 600);

    setupUi();
    setupMenu();
    setupStatusBar();
    connectSignals();

    // Debounce timer
    m_updateTimer.setSingleShot(true);
    connect(&m_updateTimer, &QTimer::timeout, this, &MainWindow::applyCorrection);

    // Load default grid image after window shows
    QTimer::singleShot(100, this, &MainWindow::loadDefaultImage);
}

void MainWindow::setupUi() {
    QWidget* central = new QWidget();
    setCentralWidget(central);

    QHBoxLayout* mainLayout = new QHBoxLayout(central);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(10);

    QSplitter* splitter = new QSplitter(Qt::Horizontal);

    // Left: Image canvas
    QWidget* leftWidget = new QWidget();
    QVBoxLayout* leftLayout = new QVBoxLayout(leftWidget);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(5);

    m_canvas = new ImageCanvas();
    leftLayout->addWidget(m_canvas, 1);

    m_gridCheckbox = new QCheckBox("Show Grid Overlay");
    m_gridCheckbox->setChecked(false);
    connect(m_gridCheckbox, &QCheckBox::toggled, m_canvas, &ImageCanvas::setShowGrid);
    leftLayout->addWidget(m_gridCheckbox);

    splitter->addWidget(leftWidget);

    // Right: Slider panel
    m_sliderPanel = new SliderPanel();
    m_sliderPanel->setMinimumWidth(250);
    m_sliderPanel->setMaximumWidth(350);
    splitter->addWidget(m_sliderPanel);

    splitter->setSizes({700, 300});
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 0);

    mainLayout->addWidget(splitter);
}

void MainWindow::setupMenu() {
    QMenuBar* menubar = menuBar();

    QMenu* fileMenu = menubar->addMenu("&File");

    QAction* openAction = new QAction("&Open Image...", this);
    openAction->setShortcut(QKeySequence::Open);
    connect(openAction, &QAction::triggered, this, &MainWindow::openImage);
    fileMenu->addAction(openAction);

    QAction* saveAction = new QAction("&Save Image...", this);
    saveAction->setShortcut(QKeySequence::Save);
    connect(saveAction, &QAction::triggered, this, &MainWindow::saveImage);
    fileMenu->addAction(saveAction);

    fileMenu->addSeparator();

    QAction* exitAction = new QAction("E&xit", this);
    exitAction->setShortcut(QKeySequence::Quit);
    connect(exitAction, &QAction::triggered, this, &QMainWindow::close);
    fileMenu->addAction(exitAction);

    QMenu* helpMenu = menubar->addMenu("&Help");

    QAction* aboutAction = new QAction("&About", this);
    connect(aboutAction, &QAction::triggered, this, &MainWindow::showAbout);
    helpMenu->addAction(aboutAction);
}

void MainWindow::setupStatusBar() {
    statusBar()->showMessage("Ready");
}

void MainWindow::connectSignals() {
    connect(m_canvas, &ImageCanvas::imageLoaded,
            this, &MainWindow::onImageLoaded);
    connect(m_sliderPanel, &SliderPanel::paramsChanged,
            this, &MainWindow::onParamsChanged);
}

void MainWindow::loadDefaultImage() {
    // Try to find grid.png from local images folder
    QStringList paths = {
        "../images/grid.png",
        "../../images/grid.png",
    };

    for (const QString& path : paths) {
        if (QFile::exists(path)) {
            cv::Mat image = cv::imread(path.toStdString());
            if (!image.empty()) {
                m_currentImage = image;
                m_canvas->setOriginalImage(image);
                applyCorrection();
                statusBar()->showMessage("Loaded: grid.png");
                return;
            }
        }
    }
    statusBar()->showMessage("Default grid image not found - drag an image to load");
}

void MainWindow::onImageLoaded(const cv::Mat& image) {
    m_currentImage = image.clone();
    statusBar()->showMessage(
        QString("Image loaded: %1x%2").arg(image.cols).arg(image.rows)
    );
    applyCorrection();
}

void MainWindow::onParamsChanged(const QMap<QString, float>& params) {
    for (auto it = params.begin(); it != params.end(); ++it) {
        m_engine.setParam(it.key().toStdString(), it.value());
    }
    m_updateTimer.start(16);
}

void MainWindow::applyCorrection() {
    if (m_currentImage.empty()) {
        return;
    }
    cv::Mat corrected = m_engine.apply(m_currentImage);
    m_canvas->setImage(corrected);
}

void MainWindow::openImage() {
    QString filePath = QFileDialog::getOpenFileName(
        this, "Open Image", "",
        "Image Files (*.png *.jpg *.jpeg *.bmp *.tiff *.tif);;All Files (*)"
    );

    if (!filePath.isEmpty()) {
        cv::Mat image = cv::imread(filePath.toStdString());
        if (!image.empty()) {
            m_currentImage = image;
            m_canvas->setOriginalImage(image);
            applyCorrection();
            statusBar()->showMessage("Loaded: " + QFileInfo(filePath).fileName());
        }
    }
}

void MainWindow::saveImage() {
    if (m_currentImage.empty()) {
        statusBar()->showMessage("No image to save");
        return;
    }

    QString filePath = QFileDialog::getSaveFileName(
        this, "Save Image", "",
        "PNG Files (*.png);;JPEG Files (*.jpg *.jpeg);;All Files (*)"
    );

    if (!filePath.isEmpty()) {
        cv::Mat displayImage = m_canvas->getDisplayImage();
        if (!displayImage.empty()) {
            cv::imwrite(filePath.toStdString(), displayImage);
            statusBar()->showMessage("Saved: " + QFileInfo(filePath).fileName());
        }
    }
}

void MainWindow::showAbout() {
    QMessageBox::about(
        this,
        "About Dewarp",
        "Dewarp - Lens Distortion Removal Tool\n\n"
        "A C++/Qt5 implementation of FisheyeGL.\n\n"
        "Drag and drop images onto the canvas.\n"
        "Use sliders to adjust distortion correction.\n"
        "Right-click image to save."
    );
}

} // namespace dewarp
