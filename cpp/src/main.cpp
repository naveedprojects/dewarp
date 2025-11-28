/**
 * Dewarp - Lens Distortion Removal Tool
 *
 * A C++/Qt5 implementation of FisheyeGL for removing
 * fisheye/barrel distortion from images.
 *
 * Usage:
 *     ./dewarp [image_path]
 */

#include <QApplication>
#include <QFile>
#include "main_window.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("Dewarp");
    app.setOrganizationName("Dewarp");

    // Set dark theme style
    app.setStyleSheet(R"(
        QMainWindow, QWidget {
            background-color: #1e1e1e;
            color: #e0e0e0;
        }
        QMenuBar {
            background-color: #2d2d2d;
            color: #e0e0e0;
        }
        QMenuBar::item:selected {
            background-color: #3d3d3d;
        }
        QMenu {
            background-color: #2d2d2d;
            color: #e0e0e0;
            border: 1px solid #555;
        }
        QMenu::item:selected {
            background-color: #4CAF50;
        }
        QGroupBox {
            font-weight: bold;
            border: 1px solid #555;
            border-radius: 4px;
            margin-top: 10px;
            padding-top: 10px;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 10px;
            padding: 0 5px;
        }
        QSlider::groove:horizontal {
            border: 1px solid #555;
            height: 6px;
            background: #333;
            border-radius: 3px;
        }
        QSlider::handle:horizontal {
            background: #4CAF50;
            border: none;
            width: 14px;
            margin: -4px 0;
            border-radius: 7px;
        }
        QSlider::handle:horizontal:hover {
            background: #66BB6A;
        }
        QComboBox {
            background-color: #333;
            border: 1px solid #555;
            border-radius: 4px;
            padding: 5px;
            color: #e0e0e0;
        }
        QComboBox:hover {
            border-color: #4CAF50;
        }
        QComboBox::drop-down {
            border: none;
        }
        QComboBox QAbstractItemView {
            background-color: #333;
            color: #e0e0e0;
            selection-background-color: #4CAF50;
        }
        QPushButton {
            background-color: #333;
            border: 1px solid #555;
            border-radius: 4px;
            padding: 5px 15px;
            color: #e0e0e0;
        }
        QPushButton:hover {
            background-color: #444;
            border-color: #4CAF50;
        }
        QPushButton:pressed {
            background-color: #4CAF50;
        }
        QScrollArea {
            border: none;
        }
        QScrollBar:vertical {
            background-color: #2d2d2d;
            width: 12px;
            border-radius: 6px;
        }
        QScrollBar::handle:vertical {
            background-color: #555;
            border-radius: 6px;
            min-height: 20px;
        }
        QScrollBar::handle:vertical:hover {
            background-color: #666;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0px;
        }
        QCheckBox {
            color: #e0e0e0;
            spacing: 8px;
        }
        QCheckBox::indicator {
            width: 16px;
            height: 16px;
            border: 1px solid #555;
            border-radius: 3px;
            background-color: #333;
        }
        QCheckBox::indicator:checked {
            background-color: #4CAF50;
            border-color: #4CAF50;
        }
        QStatusBar {
            background-color: #2d2d2d;
            color: #888;
        }
    )");

    dewarp::MainWindow window;
    window.show();

    // Default grid.png is loaded automatically via QTimer in MainWindow constructor
    // Command line image loading can be added via canvas->loadImage() if needed

    return app.exec();
}
