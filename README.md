# Dewarp - Lens Distortion Removal Tool

A desktop application for removing fisheye/barrel lens distortion from images. Available in both **Python** (PyQt6) and **C++** (Qt5 + OpenCV) implementations.

This project is a reimplementation of [FisheyeGL](https://github.com/jywarren/fisheyegl) with native desktop GUI applications.

**Repository:** https://github.com/naveedprojects/dewarp.git

![Dewarp Screenshot](python/images/grid.png)

## Features

- Real-time lens distortion correction preview
- Adjustable parameters: Fx, Fy, a, b, scale
- Preset configurations for common cameras (GoPro, Mobius Action Cam)
- Drag-and-drop image loading
- Grid overlay for alignment visualization
- Right-click to save corrected images
- **Export Script** - Generate standalone Python or C++ scripts with your configured parameters

## How It Works

The distortion correction algorithm is based on the FisheyeGL fragment shader (`fragment3.glfs`). It applies a radial distortion model using the following formula:

```
vMapping.x = x + ((y²/scale) × (x/scale)) × (-Fx)
vMapping.y = y + ((x²/scale) × (y/scale)) × (-Fy)
vMapping = vMapping × [a, b]
vMapping = vMapping / scale
```

### Parameters

| Parameter | Range | Default | Description |
|-----------|-------|---------|-------------|
| **Fx** | 0.0 - 2.0 | 0.0 | Horizontal distortion correction factor |
| **Fy** | 0.0 - 2.0 | 0.0 | Vertical distortion correction factor |
| **a** | 0.0 - 4.0 | 1.0 | Horizontal scaling multiplier |
| **b** | 0.0 - 4.0 | 1.0 | Vertical scaling multiplier |
| **scale** | 0.0 - 20.0 | 1.5 | Overall zoom/scale factor |

## Installation on Ubuntu

### Dependencies

**Python Version:**
- Python 3.8+
- PyQt6
- OpenCV (cv2)
- NumPy

**C++ Version:**
- Qt5 (Core, Widgets, Gui)
- OpenCV 4.x
- CMake 3.10+
- C++17 compatible compiler

### Install Dependencies

```bash
# Update package list
sudo apt update

# Install C++ dependencies
sudo apt install -y \
    build-essential \
    cmake \
    qtbase5-dev \
    qt5-qmake \
    libopencv-dev

# Install Python dependencies
pip3 install PyQt6 opencv-python numpy
```

> **Note:** If you encounter a TBB library conflict when installing `libopencv-dev`, run:
> ```bash
> sudo apt remove libtbb2-dev
> sudo apt install libopencv-dev
> ```

## Building

### Python Version

No build required. Run directly:

```bash
cd python
python3 main.py
```

### C++ Version

```bash
cd cpp
mkdir build && cd build
cmake ..
make -j$(nproc)
```

Run the application:

```bash
./bin/dewarp
```

> **Note:** If you encounter a snap library conflict error, run with:
> ```bash
> LD_LIBRARY_PATH="" ./bin/dewarp
> ```

## Usage

1. **Launch the application** (Python or C++ version)
2. **Load an image** by:
   - Dragging and dropping onto the canvas
   - Using File > Open (Ctrl+O)
3. **Adjust parameters** using the sliders to correct lens distortion
4. **Preview in real-time** as you adjust
5. **Save the corrected image**:
   - Right-click on the image > Save Image
   - File > Save (Ctrl+S)

### Using Presets

Select a preset from the dropdown to apply pre-configured parameters for common cameras:

- **default** - No correction (a=1, b=1, Fx=0, Fy=0, scale=1.5)
- **mobius_action_cam** - Mobius Action Camera settings
- **gopro_alternative** - Alternative GoPro correction

### Exporting Scripts

Once you've found the optimal parameters for your camera/lens:

1. Click the **"Export Script"** button
2. The tool automatically saves to the `scripts/` directory:
   - **Python version:** `python/scripts/dewarp_script.py`
   - **C++ version:** `cpp/scripts/dewarp_script.cpp` + `CMakeLists.txt`

Use the exported script to batch-process images in your own projects:

**Python:**
```python
# From the python directory
from scripts.dewarp_script import dewarp_image

# Process a single image
result = dewarp_image("input.jpg", "output.jpg")

# Or use in your pipeline
import cv2
image = cv2.imread("photo.jpg")
corrected = apply_correction(image)
```

**C++:**
```bash
# Build the exported script
cd cpp/scripts
mkdir build && cd build && cmake .. && make

# Run it
./dewarp_script input.jpg output.jpg
```

## Project Structure

```
dewarp/
├── README.md               # This file
├── python/                 # Python implementation
│   ├── main.py            # Entry point
│   ├── dewarp_core.py     # Core distortion algorithm
│   ├── gui/
│   │   ├── main_window.py # Main application window
│   │   ├── image_canvas.py# Image display widget
│   │   └── slider_panel.py# Parameter controls
│   ├── images/
│   │   └── grid.png       # Default test image
│   └── scripts/           # Exported scripts go here
│
└── cpp/                    # C++ implementation
    ├── CMakeLists.txt     # Build configuration
    ├── include/
    │   ├── dewarp_core.h  # Core algorithm header
    │   ├── main_window.h  # Main window header
    │   ├── image_canvas.h # Canvas widget header
    │   └── slider_panel.h # Slider panel header
    ├── src/
    │   ├── main.cpp       # Entry point
    │   ├── dewarp_core.cpp# Core distortion algorithm
    │   ├── main_window.cpp# Main application window
    │   ├── image_canvas.cpp# Image display widget
    │   └── slider_panel.cpp# Parameter controls
    ├── images/
    │   └── grid.png       # Default test image
    └── scripts/           # Exported scripts go here
```

## File Descriptions

### Python Files

| File | Description |
|------|-------------|
| `main.py` | Application entry point. Sets up PyQt6 app with dark theme styling. |
| `dewarp_core.py` | Core distortion correction engine. Contains `DewarpEngine` class that builds OpenCV remap tables and applies the FisheyeGL algorithm. |
| `gui/main_window.py` | Main window with menu bar, status bar, and layout. Connects canvas and slider panel. |
| `gui/image_canvas.py` | QLabel-based widget for displaying images. Handles drag-drop, grid overlay, and right-click save. |
| `gui/slider_panel.py` | Parameter sliders, presets dropdown, and export script functionality. |

### C++ Files

| File | Description |
|------|-------------|
| `main.cpp` | Application entry point. Sets up Qt5 app with dark theme styling. |
| `dewarp_core.h/cpp` | Core distortion engine with `DewarpEngine` class. Implements the same algorithm as Python version using OpenCV `cv::remap`. |
| `main_window.h/cpp` | Main `QMainWindow` with menu, status bar, and connections. |
| `image_canvas.h/cpp` | `QLabel`-based widget for image display with drag-drop and grid overlay. |
| `slider_panel.h/cpp` | Parameter sliders using custom `ParamSlider` widget, presets, and export functionality. |

## Algorithm Details

The distortion correction works by creating a remapping table that specifies where each output pixel should sample from the input image. The algorithm:

1. **Normalize coordinates** to range [-1, 1]
2. **Apply radial distortion formula** based on Fx, Fy, a, b, scale parameters
3. **Convert to texture coordinates** [0, 1] with Y-axis flip (GL convention)
4. **Convert to pixel coordinates** and use OpenCV's `remap()` for interpolation

The precomputed remap tables are cached and only regenerated when parameters or image size changes, ensuring smooth real-time preview.

## Troubleshooting

### Python: "ModuleNotFoundError: No module named 'PyQt6'"

```bash
pip3 install PyQt6
```

### C++: "Qt5 not found"

```bash
sudo apt install qtbase5-dev qt5-qmake
```

### C++: "OpenCV not found"

```bash
sudo apt install libopencv-dev
```

### C++: "symbol lookup error" when running

This is a snap library conflict. Run with:
```bash
LD_LIBRARY_PATH="" ./bin/dewarp
```

### Image appears too zoomed or incorrect

Reset to default parameters and try adjusting one parameter at a time. Start with small Fx/Fy values (0.1-0.3) for typical action cameras.

## Credits

- Based on [FisheyeGL](https://github.com/jywarren/fisheyegl) by Jeffrey Warren
- Uses the fragment3.glfs shader algorithm

## License

MIT License
