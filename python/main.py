#!/usr/bin/env python3
"""
Dewarp - Lens Distortion Removal Tool

A Python/PyQt6 implementation of FisheyeGL.

Usage:
    python main.py [image_path]
"""

import sys
import os

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from PyQt6.QtWidgets import QApplication
from PyQt6.QtCore import Qt

from gui.main_window import MainWindow


def main():
    app = QApplication(sys.argv)
    app.setApplicationName("Dewarp")

    # Simple dark theme
    app.setStyleSheet("""
        QMainWindow, QWidget {
            background-color: #1e1e1e;
            color: #e0e0e0;
        }
        QMenuBar {
            background-color: #2d2d2d;
        }
        QMenuBar::item:selected {
            background-color: #3d3d3d;
        }
        QMenu {
            background-color: #2d2d2d;
            border: 1px solid #555;
        }
        QMenu::item:selected {
            background-color: #4CAF50;
        }
        QSlider::groove:horizontal {
            border: 1px solid #555;
            height: 6px;
            background: #333;
            border-radius: 3px;
        }
        QSlider::handle:horizontal {
            background: #4CAF50;
            width: 14px;
            margin: -4px 0;
            border-radius: 7px;
        }
        QComboBox {
            background-color: #333;
            border: 1px solid #555;
            border-radius: 4px;
            padding: 5px;
        }
        QComboBox QAbstractItemView {
            background-color: #333;
            selection-background-color: #4CAF50;
        }
        QPushButton {
            background-color: #333;
            border: 1px solid #555;
            border-radius: 4px;
            padding: 5px 15px;
        }
        QPushButton:hover {
            background-color: #444;
            border-color: #4CAF50;
        }
        QCheckBox {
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
        }
        QStatusBar {
            background-color: #2d2d2d;
            color: #888;
        }
        QSplitter::handle {
            background-color: #333;
        }
    """)

    window = MainWindow()
    window.show()

    # Load image from command line if provided
    if len(sys.argv) > 1 and os.path.exists(sys.argv[1]):
        window.canvas.load_image(sys.argv[1])

    sys.exit(app.exec())


if __name__ == "__main__":
    main()
