"""
Slider panel widget for adjusting lens distortion parameters.
Matches FisheyeGL layout exactly.
"""

from PyQt6.QtWidgets import (
    QWidget, QVBoxLayout, QHBoxLayout, QLabel, QSlider, QComboBox, QPushButton,
    QFileDialog, QMessageBox
)
from PyQt6.QtCore import Qt, pyqtSignal
from typing import Dict
import os

from dewarp_core import LensParams, PRESETS


class ParamSlider(QWidget):
    """A labeled slider with value display - matches FisheyeGL style."""

    value_changed = pyqtSignal(float)

    def __init__(self, name: str, min_val: float, max_val: float,
                 default: float, step: float = 0.01, parent=None):
        super().__init__(parent)
        self.name = name
        self.min_val = min_val
        self.max_val = max_val
        self.step = step
        self._scale = int(1.0 / step)

        layout = QVBoxLayout(self)
        layout.setContentsMargins(0, 5, 0, 5)
        layout.setSpacing(2)

        # Label row
        label_row = QHBoxLayout()
        label_row.setSpacing(5)

        self.name_label = QLabel(f"<b>{name}</b>")
        label_row.addWidget(self.name_label)
        label_row.addStretch()

        layout.addLayout(label_row)

        # Slider row with value
        slider_row = QHBoxLayout()
        slider_row.setSpacing(10)

        self.slider = QSlider(Qt.Orientation.Horizontal)
        self.slider.setMinimum(int(min_val * self._scale))
        self.slider.setMaximum(int(max_val * self._scale))
        self.slider.setValue(int(default * self._scale))
        self.slider.valueChanged.connect(self._on_slider_changed)
        slider_row.addWidget(self.slider, stretch=1)

        self.value_label = QLabel(f"{default}")
        self.value_label.setMinimumWidth(40)
        self.value_label.setStyleSheet("color: #4CAF50;")
        slider_row.addWidget(self.value_label)

        layout.addLayout(slider_row)

    def _on_slider_changed(self, value: int):
        float_value = value / self._scale
        self.value_label.setText(f"{float_value}")
        self.value_changed.emit(float_value)

    def get_value(self) -> float:
        return self.slider.value() / self._scale

    def set_value(self, value: float):
        self.slider.blockSignals(True)
        self.slider.setValue(int(value * self._scale))
        self.value_label.setText(f"{value}")
        self.slider.blockSignals(False)


class SliderPanel(QWidget):
    """Panel containing all parameter sliders - matches FisheyeGL layout."""

    params_changed = pyqtSignal(dict)

    def __init__(self, parent=None):
        super().__init__(parent)
        self.sliders: Dict[str, ParamSlider] = {}
        self._setup_ui()

    def _setup_ui(self):
        layout = QVBoxLayout(self)
        layout.setContentsMargins(10, 10, 10, 10)
        layout.setSpacing(5)

        # Parameter display at top (like FisheyeGL)
        self.params_label = QLabel()
        self.params_label.setWordWrap(True)
        self.params_label.setStyleSheet("""
            QLabel {
                background-color: #333;
                padding: 8px;
                border-radius: 4px;
                font-family: monospace;
            }
        """)
        layout.addWidget(self.params_label)

        # Instructions
        instructions = QLabel(
            "Drag a new image onto the canvas to load it.\n"
            "Right-click image to download.\n"
            "Use the sliders to adjust the correction."
        )
        instructions.setWordWrap(True)
        instructions.setStyleSheet("color: #888; margin: 10px 0;")
        layout.addWidget(instructions)

        # Sliders matching FisheyeGL order and ranges
        slider_configs = [
            ("Fx", 0.0, 2.0, 0.0, 0.01),
            ("Fy", 0.0, 2.0, 0.0, 0.01),
            ("a", 0.0, 4.0, 1.0, 0.001),
            ("b", 0.0, 4.0, 1.0, 0.001),
            ("scale", 0.0, 20.0, 1.5, 0.001),
        ]

        for name, min_val, max_val, default, step in slider_configs:
            slider = ParamSlider(name, min_val, max_val, default, step)
            slider.value_changed.connect(lambda v, n=name: self._on_param_changed(n, v))
            self.sliders[name] = slider
            layout.addWidget(slider)

        layout.addStretch()

        # Presets section at bottom
        presets_label = QLabel("<b>Presets</b>")
        layout.addWidget(presets_label)

        preset_row = QHBoxLayout()
        self.preset_combo = QComboBox()
        self.preset_combo.addItems(list(PRESETS.keys()))
        self.preset_combo.currentTextChanged.connect(self._on_preset_changed)
        preset_row.addWidget(self.preset_combo)

        reset_btn = QPushButton("Reset")
        reset_btn.clicked.connect(self._reset_params)
        preset_row.addWidget(reset_btn)

        layout.addLayout(preset_row)

        # Export Script button
        layout.addSpacing(10)
        export_btn = QPushButton("Export Script")
        export_btn.setStyleSheet("""
            QPushButton {
                background-color: #4CAF50;
                color: white;
                font-weight: bold;
                padding: 8px;
            }
            QPushButton:hover {
                background-color: #66BB6A;
            }
        """)
        export_btn.clicked.connect(self._export_script)
        layout.addWidget(export_btn)

        self._update_params_display()

    def _on_param_changed(self, name: str, value: float):
        self._update_params_display()
        self.params_changed.emit(self.get_params())

    def _on_preset_changed(self, preset_name: str):
        if preset_name in PRESETS:
            params = PRESETS[preset_name]
            self.set_params(
                Fx=params.Fx, Fy=params.Fy,
                a=params.a, b=params.b, scale=params.scale
            )

    def _reset_params(self):
        self.preset_combo.setCurrentText("default")
        self._on_preset_changed("default")

    def _update_params_display(self):
        params = self.get_params()
        text = (
            f"a: {params.get('a', 1)}, b: {params.get('b', 1)}, "
            f"Fx: {params.get('Fx', 0)}, Fy: {params.get('Fy', 0)}, "
            f"scale: {params.get('scale', 1.5)}"
        )
        self.params_label.setText(text)

    def get_params(self) -> Dict[str, float]:
        return {name: slider.get_value() for name, slider in self.sliders.items()}

    def set_params(self, **kwargs):
        for name, value in kwargs.items():
            if name in self.sliders:
                self.sliders[name].set_value(value)
        self._update_params_display()
        self.params_changed.emit(self.get_params())

    def _export_script(self):
        """Export a standalone Python script with current parameters."""
        # Get the scripts directory relative to the python folder
        base_dir = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
        scripts_dir = os.path.join(base_dir, "scripts")

        # Create scripts directory if it doesn't exist
        os.makedirs(scripts_dir, exist_ok=True)

        file_path = os.path.join(scripts_dir, "dewarp_script.py")
        params = self.get_params()
        script_content = self._generate_python_script(params)

        try:
            with open(file_path, 'w') as f:
                f.write(script_content)
            QMessageBox.information(
                self, "Export Successful",
                f"Script exported to:\n{file_path}\n\n"
                "Usage:\n"
                "  cd scripts\n"
                "  python dewarp_script.py input.jpg output.jpg\n\n"
                "Or import in your code:\n"
                "  from scripts.dewarp_script import dewarp_image"
            )
        except Exception as e:
            QMessageBox.critical(self, "Export Failed", f"Error: {e}")

    def _generate_python_script(self, params: Dict[str, float]) -> str:
        """Generate standalone Python dewarp script."""
        return f'''#!/usr/bin/env python3
"""
Dewarp Script - Lens Distortion Removal

Generated with current parameters:
  a={params['a']}, b={params['b']}, Fx={params['Fx']}, Fy={params['Fy']}, scale={params['scale']}

Usage:
  python dewarp_script.py input.jpg output.jpg

Or import in your code:
  from dewarp_script import dewarp_image
  result = dewarp_image("input.jpg", "output.jpg")
"""

import cv2
import numpy as np
import sys


# Lens distortion parameters (configured in Dewarp GUI)
PARAMS = {{
    "a": {params['a']},
    "b": {params['b']},
    "Fx": {params['Fx']},
    "Fy": {params['Fy']},
    "scale": {params['scale']},
}}


def dewarp_image(input_path: str, output_path: str = None) -> np.ndarray:
    """
    Apply lens distortion correction to an image.

    Args:
        input_path: Path to input image
        output_path: Optional path to save corrected image

    Returns:
        Corrected image as numpy array (BGR format)
    """
    image = cv2.imread(input_path)
    if image is None:
        raise ValueError(f"Could not read image: {{input_path}}")

    corrected = apply_correction(image)

    if output_path:
        cv2.imwrite(output_path, corrected)
        print(f"Saved corrected image to: {{output_path}}")

    return corrected


def apply_correction(image: np.ndarray) -> np.ndarray:
    """
    Apply lens distortion correction using the configured parameters.

    This implements the FisheyeGL fragment3.glfs shader algorithm.
    """
    height, width = image.shape[:2]

    a = PARAMS["a"]
    b = PARAMS["b"]
    Fx = PARAMS["Fx"]
    Fy = PARAMS["Fy"]
    scale = PARAMS["scale"]

    # Create normalized coordinate grids (-1 to 1)
    x = np.linspace(-1, 1, width)
    y = np.linspace(-1, 1, height)
    x_grid, y_grid = np.meshgrid(x, y)

    # Apply distortion formula from FisheyeGL fragment3.glfs:
    # vMapping.x = x + ((y^2/scale) * x/scale) * (-Fx)
    # vMapping.y = y + ((x^2/scale) * y/scale) * (-Fy)
    map_x = x_grid + ((y_grid ** 2 / scale) * (x_grid / scale)) * (-Fx)
    map_y = y_grid + ((x_grid ** 2 / scale) * (y_grid / scale)) * (-Fy)

    # Multiply by a, b
    map_x = map_x * a
    map_y = map_y * b

    # Divide by scale
    map_x = map_x / scale
    map_y = map_y / scale

    # Convert to texture coordinates (0 to 1)
    # GLCoord2TextureCoord: glCoord * vec2(1.0, -1.0) / 2.0 + vec2(0.5, 0.5)
    tex_x = map_x * 0.5 + 0.5
    tex_y = map_y * (-0.5) + 0.5  # Y is flipped in GL

    # Convert to pixel coordinates
    pixel_x = (tex_x * (width - 1)).astype(np.float32)
    pixel_y = (tex_y * (height - 1)).astype(np.float32)

    # Apply remapping
    corrected = cv2.remap(
        image, pixel_x, pixel_y,
        interpolation=cv2.INTER_LINEAR,
        borderMode=cv2.BORDER_CONSTANT,
        borderValue=(0, 0, 0)
    )

    return corrected


if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("Usage: python dewarp_script.py <input_image> [output_image]")
        print("\\nExample:")
        print("  python dewarp_script.py photo.jpg corrected.jpg")
        sys.exit(1)

    input_file = sys.argv[1]
    output_file = sys.argv[2] if len(sys.argv) > 2 else None

    if output_file is None:
        # Generate output filename
        import os
        base, ext = os.path.splitext(input_file)
        output_file = f"{{base}}_corrected{{ext}}"

    result = dewarp_image(input_file, output_file)
    print(f"Correction applied. Output size: {{result.shape[1]}}x{{result.shape[0]}}")
'''
