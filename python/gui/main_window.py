"""
Main application window for the Dewarp tool.
Matches FisheyeGL layout.
"""

import os
from PyQt6.QtWidgets import (
    QMainWindow, QWidget, QHBoxLayout, QVBoxLayout,
    QMenuBar, QMenu, QFileDialog, QStatusBar, QSplitter,
    QCheckBox, QMessageBox
)
from PyQt6.QtCore import Qt, QTimer
from PyQt6.QtGui import QAction, QKeySequence
import cv2
import numpy as np
from typing import Optional

from dewarp_core import DewarpEngine
from gui.image_canvas import ImageCanvas
from gui.slider_panel import SliderPanel


class MainWindow(QMainWindow):
    """Main application window."""

    def __init__(self):
        super().__init__()
        self.setWindowTitle("Dewarp - Lens Distortion Removal")
        self.setMinimumSize(800, 500)
        self.resize(1000, 600)

        self.engine = DewarpEngine()
        self._current_image: Optional[np.ndarray] = None

        self._setup_ui()
        self._setup_menu()
        self._setup_statusbar()
        self._connect_signals()

        # Debounce timer for smooth updates
        self._update_timer = QTimer()
        self._update_timer.setSingleShot(True)
        self._update_timer.timeout.connect(self._apply_correction)

        # Load default grid image
        QTimer.singleShot(100, self._load_default_image)

    def _setup_ui(self):
        """Setup the main UI layout - matches FisheyeGL."""
        central = QWidget()
        self.setCentralWidget(central)

        main_layout = QHBoxLayout(central)
        main_layout.setContentsMargins(10, 10, 10, 10)
        main_layout.setSpacing(10)

        # Use splitter for resizable panels
        splitter = QSplitter(Qt.Orientation.Horizontal)

        # Left: Image canvas
        left_widget = QWidget()
        left_layout = QVBoxLayout(left_widget)
        left_layout.setContentsMargins(0, 0, 0, 0)
        left_layout.setSpacing(5)

        self.canvas = ImageCanvas()
        left_layout.addWidget(self.canvas, stretch=1)

        # Grid overlay checkbox
        self.grid_checkbox = QCheckBox("Show Grid Overlay")
        self.grid_checkbox.setChecked(False)
        self.grid_checkbox.toggled.connect(self.canvas.set_show_grid)
        left_layout.addWidget(self.grid_checkbox)

        splitter.addWidget(left_widget)

        # Right: Slider panel
        self.slider_panel = SliderPanel()
        self.slider_panel.setMinimumWidth(250)
        self.slider_panel.setMaximumWidth(350)
        splitter.addWidget(self.slider_panel)

        # Set initial splitter sizes (70% canvas, 30% controls)
        splitter.setSizes([700, 300])
        splitter.setStretchFactor(0, 1)
        splitter.setStretchFactor(1, 0)

        main_layout.addWidget(splitter)

    def _setup_menu(self):
        """Setup menu bar."""
        menubar = self.menuBar()

        # File menu
        file_menu = menubar.addMenu("&File")

        open_action = QAction("&Open Image...", self)
        open_action.setShortcut(QKeySequence.StandardKey.Open)
        open_action.triggered.connect(self._open_image)
        file_menu.addAction(open_action)

        save_action = QAction("&Save Image...", self)
        save_action.setShortcut(QKeySequence.StandardKey.Save)
        save_action.triggered.connect(self._save_image)
        file_menu.addAction(save_action)

        file_menu.addSeparator()

        exit_action = QAction("E&xit", self)
        exit_action.setShortcut(QKeySequence.StandardKey.Quit)
        exit_action.triggered.connect(self.close)
        file_menu.addAction(exit_action)

        # Help menu
        help_menu = menubar.addMenu("&Help")

        about_action = QAction("&About", self)
        about_action.triggered.connect(self._show_about)
        help_menu.addAction(about_action)

    def _setup_statusbar(self):
        """Setup status bar."""
        self.statusbar = QStatusBar()
        self.setStatusBar(self.statusbar)
        self.statusbar.showMessage("Ready")

    def _connect_signals(self):
        """Connect widget signals."""
        self.canvas.image_loaded.connect(self._on_image_loaded)
        self.slider_panel.params_changed.connect(self._on_params_changed)

    def _load_default_image(self):
        """Load the default grid.png image."""
        # Try multiple paths to find the grid image
        base_dir = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
        possible_paths = [
            os.path.join(base_dir, "images", "grid.png"),  # Local images folder
        ]

        for path in possible_paths:
            path = os.path.normpath(path)
            if os.path.exists(path):
                image = cv2.imread(path)
                if image is not None:
                    self._current_image = image
                    self.canvas.set_original_image(image)
                    self._apply_correction()
                    self.statusbar.showMessage(f"Loaded: grid.png")
                    return

        self.statusbar.showMessage("Default grid image not found - drag an image to load")

    def _on_image_loaded(self, image: np.ndarray):
        """Handle new image loaded via drag-drop."""
        self._current_image = image
        h, w = image.shape[:2]
        self.statusbar.showMessage(f"Image loaded: {w}x{h}")
        self._apply_correction()

    def _on_params_changed(self, params: dict):
        """Handle parameter changes."""
        self.engine.set_params(**params)
        # Debounce updates for smooth slider interaction
        self._update_timer.start(16)  # ~60fps

    def _apply_correction(self):
        """Apply distortion correction and update display."""
        if self._current_image is None:
            return

        corrected = self.engine.apply(self._current_image)
        self.canvas.set_image(corrected)

    def _open_image(self):
        """Open image file dialog."""
        file_path, _ = QFileDialog.getOpenFileName(
            self, "Open Image", "",
            "Image Files (*.png *.jpg *.jpeg *.bmp *.tiff *.tif);;All Files (*)"
        )

        if file_path:
            image = cv2.imread(file_path)
            if image is not None:
                self._current_image = image
                self.canvas.set_original_image(image)
                self._apply_correction()
                self.statusbar.showMessage(f"Loaded: {os.path.basename(file_path)}")

    def _save_image(self):
        """Save corrected image."""
        if self._current_image is None:
            self.statusbar.showMessage("No image to save")
            return

        file_path, _ = QFileDialog.getSaveFileName(
            self, "Save Image", "",
            "PNG Files (*.png);;JPEG Files (*.jpg *.jpeg);;All Files (*)"
        )

        if file_path:
            display_image = self.canvas.get_display_image()
            if display_image is not None:
                cv2.imwrite(file_path, display_image)
                self.statusbar.showMessage(f"Saved: {os.path.basename(file_path)}")

    def _show_about(self):
        """Show about dialog."""
        QMessageBox.about(
            self,
            "About Dewarp",
            "Dewarp - Lens Distortion Removal Tool\n\n"
            "A Python/PyQt6 implementation of FisheyeGL.\n\n"
            "Drag and drop images onto the canvas.\n"
            "Use sliders to adjust distortion correction.\n"
            "Right-click image to save."
        )
