"""
Core distortion correction algorithm.
Reproduces the FisheyeGL fragment3.glfs shader logic exactly.

Shader algorithm:
    vMapping.x = x + ((y^2/scale) * x/scale) * (-Fx)
    vMapping.y = y + ((x^2/scale) * y/scale) * (-Fy)
    vMapping = vMapping * [a, b]
    vMapping = GLCoord2TextureCoord(vMapping / scale)
"""

import numpy as np
import cv2
from dataclasses import dataclass
from typing import Optional


@dataclass
class LensParams:
    """Lens distortion parameters matching FisheyeGL defaults."""
    a: float = 1.0       # 0 to 4, default 1.0
    b: float = 1.0       # 0 to 4, default 1.0
    Fx: float = 0.0      # 0 to 2, default 0.0
    Fy: float = 0.0      # 0 to 2, default 0.0
    scale: float = 1.5   # 0 to 20, default 1.5


class DewarpEngine:
    """Engine for applying lens distortion correction to images."""

    def __init__(self):
        self.params = LensParams()
        self._map_x: Optional[np.ndarray] = None
        self._map_y: Optional[np.ndarray] = None
        self._last_shape: Optional[tuple] = None
        self._maps_dirty = True

    def set_params(self, **kwargs):
        """Update lens parameters."""
        for key, value in kwargs.items():
            if hasattr(self.params, key):
                setattr(self.params, key, value)
                self._maps_dirty = True

    def _build_maps(self, height: int, width: int):
        """
        Build the distortion correction maps.
        Exactly replicates FisheyeGL fragment3.glfs shader.
        """
        if not self._maps_dirty and self._last_shape == (height, width):
            return

        # Create normalized coordinate grids (-1 to 1)
        # vPosition in shader goes from -1 to 1
        x_norm = np.linspace(-1, 1, width).astype(np.float32)
        y_norm = np.linspace(-1, 1, height).astype(np.float32)
        x_grid, y_grid = np.meshgrid(x_norm, y_norm)

        scale = self.params.scale
        Fx = self.params.Fx
        Fy = self.params.Fy
        a = self.params.a
        b = self.params.b

        # Apply distortion formula from fragment3.glfs:
        # vMapping.x = vMapping.x + ((pow(vPos.y, 2.0)/scale)*vPos.x/scale)*-Fx
        # vMapping.y = vMapping.y + ((pow(vPos.x, 2.0)/scale)*vPos.y/scale)*-Fy
        map_x = x_grid + ((y_grid ** 2 / scale) * (x_grid / scale)) * (-Fx)
        map_y = y_grid + ((x_grid ** 2 / scale) * (y_grid / scale)) * (-Fy)

        # vMapping = vMapping * uLensS.xy  (multiply by a, b)
        map_x = map_x * a
        map_y = map_y * b

        # GLCoord2TextureCoord(vMapping/scale):
        # return glCoord * vec2(1.0, -1.0) / 2.0 + vec2(0.5, 0.5)
        map_x = map_x / scale
        map_y = map_y / scale

        # Convert to texture coordinates (0 to 1)
        tex_x = map_x * 0.5 + 0.5
        tex_y = map_y * (-0.5) + 0.5  # Y is flipped in GL

        # Convert to pixel coordinates
        self._map_x = (tex_x * (width - 1)).astype(np.float32)
        self._map_y = (tex_y * (height - 1)).astype(np.float32)

        self._last_shape = (height, width)
        self._maps_dirty = False

    def apply(self, image: np.ndarray) -> np.ndarray:
        """
        Apply distortion correction to an image.

        Args:
            image: Input image (BGR or RGB, uint8)

        Returns:
            Corrected image
        """
        if image is None or image.size == 0:
            return image

        height, width = image.shape[:2]
        self._build_maps(height, width)

        # Use cv2.remap for efficient image remapping
        corrected = cv2.remap(
            image,
            self._map_x,
            self._map_y,
            interpolation=cv2.INTER_LINEAR,
            borderMode=cv2.BORDER_CONSTANT,
            borderValue=(0, 0, 0)
        )

        return corrected

    def invalidate_maps(self):
        """Force rebuild of distortion maps on next apply."""
        self._maps_dirty = True


# Preset configurations for common cameras
PRESETS = {
    "default": LensParams(),
    "mobius_action_cam": LensParams(
        a=1.048, b=1.059, Fx=0.09, Fy=0.22, scale=1.087
    ),
    "gopro_alternative": LensParams(
        a=1.0, b=1.0, Fx=0.16, Fy=0.16, scale=1.087
    ),
}


def get_preset(name: str) -> LensParams:
    """Get a preset configuration by name."""
    return PRESETS.get(name, PRESETS["default"])
