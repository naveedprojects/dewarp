#!/usr/bin/env python3
"""
Dewarp Script - Lens Distortion Removal

Generated with current parameters:
  a=1.0, b=1.0, Fx=0.0, Fy=1.1, scale=1.5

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
PARAMS = {
    "a": 1.0,
    "b": 1.0,
    "Fx": 0.0,
    "Fy": 1.1,
    "scale": 1.5,
}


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
        raise ValueError(f"Could not read image: {input_path}")

    corrected = apply_correction(image)

    if output_path:
        cv2.imwrite(output_path, corrected)
        print(f"Saved corrected image to: {output_path}")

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
        print("\nExample:")
        print("  python dewarp_script.py photo.jpg corrected.jpg")
        sys.exit(1)

    input_file = sys.argv[1]
    output_file = sys.argv[2] if len(sys.argv) > 2 else None

    if output_file is None:
        # Generate output filename
        import os
        base, ext = os.path.splitext(input_file)
        output_file = f"{base}_corrected{ext}"

    result = dewarp_image(input_file, output_file)
    print(f"Correction applied. Output size: {result.shape[1]}x{result.shape[0]}")
