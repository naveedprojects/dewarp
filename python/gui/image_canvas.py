"""
Image canvas widget for displaying the corrected image.
Supports drag-drop for loading images and right-click to save.
"""

from PyQt6.QtWidgets import QLabel, QMenu, QFileDialog, QSizePolicy
from PyQt6.QtCore import Qt, pyqtSignal
from PyQt6.QtGui import QPixmap, QImage, QPainter, QPen, QAction
import numpy as np
import cv2
from typing import Optional


class ImageCanvas(QLabel):
    """Widget for displaying images with optional grid overlay."""

    image_loaded = pyqtSignal(np.ndarray)

    def __init__(self, parent=None):
        super().__init__(parent)
        self._original_image: Optional[np.ndarray] = None
        self._display_image: Optional[np.ndarray] = None
        self._show_grid = False
        self._grid_spacing = 50

        # Setup widget
        self.setMinimumSize(200, 150)
        self.setSizePolicy(QSizePolicy.Policy.Expanding, QSizePolicy.Policy.Expanding)
        self.setAlignment(Qt.AlignmentFlag.AlignCenter)
        self.setAcceptDrops(True)
        self.setScaledContents(False)

        # Default style
        self._set_empty_style()

    def _set_empty_style(self):
        """Style when no image is loaded."""
        self.setText("Drag and drop an image here")
        self.setStyleSheet("""
            QLabel {
                background-color: #2d2d2d;
                border: 2px dashed #555;
                color: #888;
                font-size: 14px;
            }
        """)

    def _set_image_style(self):
        """Style when image is loaded."""
        self.setStyleSheet("QLabel { background-color: #1e1e1e; }")

    def set_image(self, image: np.ndarray):
        """Set the image to display (corrected image)."""
        self._display_image = image
        self._update_display()

    def set_original_image(self, image: np.ndarray):
        """Set the original (uncorrected) image."""
        self._original_image = image.copy()
        self.image_loaded.emit(self._original_image)

    def get_original_image(self) -> Optional[np.ndarray]:
        """Get the original image."""
        return self._original_image

    def get_display_image(self) -> Optional[np.ndarray]:
        """Get the currently displayed (corrected) image."""
        return self._display_image

    def set_show_grid(self, show: bool):
        """Toggle grid overlay."""
        self._show_grid = show
        self._update_display()

    def _update_display(self):
        """Update the displayed pixmap."""
        if self._display_image is None:
            return

        image = self._display_image

        # Convert numpy array to QImage
        if len(image.shape) == 2:
            # Grayscale
            h, w = image.shape
            bytes_per_line = w
            qimage = QImage(image.data, w, h, bytes_per_line, QImage.Format.Format_Grayscale8)
        else:
            # Color (BGR to RGB)
            h, w, ch = image.shape
            rgb_image = cv2.cvtColor(image, cv2.COLOR_BGR2RGB)
            bytes_per_line = ch * w
            qimage = QImage(rgb_image.data, w, h, bytes_per_line, QImage.Format.Format_RGB888)

        pixmap = QPixmap.fromImage(qimage.copy())

        # Draw grid overlay if enabled
        if self._show_grid:
            pixmap = self._draw_grid(pixmap)

        # Scale to fit the label while maintaining aspect ratio
        scaled_pixmap = pixmap.scaled(
            self.size(),
            Qt.AspectRatioMode.KeepAspectRatio,
            Qt.TransformationMode.SmoothTransformation
        )

        self.setPixmap(scaled_pixmap)
        self._set_image_style()

    def _draw_grid(self, pixmap: QPixmap) -> QPixmap:
        """Draw a grid overlay on the pixmap."""
        result = QPixmap(pixmap)
        painter = QPainter(result)
        painter.setPen(QPen(Qt.GlobalColor.red, 1, Qt.PenStyle.SolidLine))

        w, h = result.width(), result.height()
        spacing = self._grid_spacing

        # Draw vertical lines
        for x in range(0, w, spacing):
            painter.drawLine(x, 0, x, h)

        # Draw horizontal lines
        for y in range(0, h, spacing):
            painter.drawLine(0, y, w, y)

        painter.end()
        return result

    def resizeEvent(self, event):
        """Handle resize to update the display."""
        super().resizeEvent(event)
        if self._display_image is not None:
            self._update_display()

    def dragEnterEvent(self, event):
        """Handle drag enter event."""
        if event.mimeData().hasUrls():
            for url in event.mimeData().urls():
                path = url.toLocalFile().lower()
                if path.endswith(('.png', '.jpg', '.jpeg', '.bmp', '.tiff', '.tif')):
                    event.acceptProposedAction()
                    self.setStyleSheet("""
                        QLabel {
                            background-color: #3d3d3d;
                            border: 2px dashed #4CAF50;
                        }
                    """)
                    return
        event.ignore()

    def dragLeaveEvent(self, event):
        """Handle drag leave event."""
        if self._display_image is None:
            self._set_empty_style()
        else:
            self._set_image_style()

    def dropEvent(self, event):
        """Handle drop event to load image."""
        urls = event.mimeData().urls()
        if urls:
            file_path = urls[0].toLocalFile()
            self.load_image(file_path)

    def load_image(self, file_path: str) -> bool:
        """Load an image from file."""
        try:
            image = cv2.imread(file_path)
            if image is not None:
                self._original_image = image
                self._display_image = image.copy()
                self._update_display()
                self.image_loaded.emit(self._original_image)
                return True
        except Exception as e:
            print(f"Error loading image: {e}")
        return False

    def contextMenuEvent(self, event):
        """Show context menu for saving image."""
        if self._display_image is None:
            return

        menu = QMenu(self)
        save_action = QAction("Save Image...", self)
        save_action.triggered.connect(self._save_image)
        menu.addAction(save_action)
        menu.exec(event.globalPos())

    def _save_image(self):
        """Save the current display image."""
        if self._display_image is None:
            return

        file_path, _ = QFileDialog.getSaveFileName(
            self,
            "Save Image",
            "",
            "PNG Files (*.png);;JPEG Files (*.jpg *.jpeg);;All Files (*)"
        )

        if file_path:
            cv2.imwrite(file_path, self._display_image)
