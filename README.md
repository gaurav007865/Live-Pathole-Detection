# Live Pothole Detection System

A real-time pothole detection system built with HTML, CSS, and C++ using OpenCV for computer vision processing.

## 🚀 Features

- **Real-time Detection**: Live camera feed processing for instant pothole detection
- **Multiple Detection Methods**: Edge detection, contour analysis, and blob detection
- **Adjustable Sensitivity**: Configurable detection parameters for different road conditions
- **Modern Web Interface**: Responsive design with real-time statistics and controls
- **Image Capture**: Save detected pothole images for analysis
- **Performance Metrics**: Processing time and confidence scoring
- **Cross-platform**: Works on Windows, macOS, and Linux

## 🏗️ System Architecture

```
┌─────────────────┐    ┌──────────────────┐    ┌─────────────────┐
│   Web Frontend  │    │   C++ Backend    │    │   Camera Feed   │
│   (HTML/CSS/JS) │◄──►│   (OpenCV)       │◄──►│   (USB/Webcam)  │
└─────────────────┘    └──────────────────┘    └─────────────────┘
```

## 📋 Prerequisites

### For C++ Backend:
- **C++ Compiler**: GCC 7+, Clang 6+, or MSVC 2017+
- **CMake**: Version 3.10 or higher
- **OpenCV**: Version 4.5+ with development headers
- **Git**: For downloading dependencies

### For Web Frontend:
- **Modern Web Browser**: Chrome, Firefox, Safari, or Edge
- **Camera Access**: USB webcam or built-in camera

## 🛠️ Installation

### 1. Install OpenCV

#### Windows:
```bash
# Using vcpkg (recommended)
vcpkg install opencv

# Or download pre-built binaries from OpenCV website
```

#### macOS:
```bash
# Using Homebrew
brew install opencv

# Or using MacPorts
sudo port install opencv
```

#### Linux (Ubuntu/Debian):
```bash
sudo apt update
sudo apt install libopencv-dev
```

### 2. Clone and Build

```bash
# Clone the repository
git clone <repository-url>
cd pothole-detection

# Create build directory
mkdir build
cd build

# Build the standalone detector
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)

# Build the web server
cmake -f ../CMakeLists_web.txt .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

## 🚀 Usage

### Method 1: Standalone Detection (Command Line)

```bash
# Basic usage
./bin/pothole_detector road_image.jpg

# With template matching
./bin/pothole_detector road_image.jpg template.jpg

# Help
./bin/pothole_detector --help
```

### Method 2: Web Interface (Recommended)

1. **Start the web server:**
   ```bash
   ./bin/web_server 8080
   ```

2. **Open your browser:**
   ```
   http://localhost:8080
   ```

3. **Allow camera access** when prompted

4. **Click "Start Detection"** to begin real-time pothole detection

## 🎯 Detection Methods

### 1. Edge Detection & Contour Analysis
- Uses Canny edge detection
- Analyzes contour properties (area, perimeter, circularity)
- Filters based on shape characteristics typical of potholes

### 2. Template Matching
- Compares against known pothole templates
- Adjustable similarity threshold
- Useful for consistent road conditions

### 3. Blob Detection
- Identifies dark regions in the image
- Configurable size and shape constraints
- Good for detecting irregular surface depressions

## ⚙️ Configuration

### Detection Parameters

- **Sensitivity**: Adjust detection threshold (0-100%)
- **Update Interval**: Frame processing frequency (100-5000ms)
- **Area Constraints**: Minimum and maximum detection sizes
- **Circularity Threshold**: Shape filtering for contour analysis

### Performance Tuning

```cpp
// In pothole_detector.cpp
detector.setDetectionThreshold(0.7);    // 70% confidence
detector.setAreaConstraints(100, 10000); // Min/max area in pixels
```

## 📊 API Endpoints

### POST /api/detect
Process an image for pothole detection

**Request:**
- `image`: Image file (JPEG/PNG)
- `sensitivity`: Detection sensitivity (0-100)

**Response:**
```json
{
  "success": true,
  "detections": [
    {
      "id": 1,
      "x": 150,
      "y": 200,
      "width": 80,
      "height": 60,
      "area": 4800
    }
  ],
  "count": 1,
  "processing_time": 45,
  "confidence": 85,
  "image_size": {
    "width": 1280,
    "height": 720
  }
}
```

### GET /api/health
System health check

### GET /api/stats
Detection statistics

## 🔧 Troubleshooting

### Common Issues

1. **Camera not accessible:**
   - Check browser permissions
   - Ensure no other application is using the camera
   - Try refreshing the page

2. **OpenCV not found:**
   - Verify OpenCV installation
   - Check CMake configuration
   - Set OpenCV_DIR environment variable

3. **Build errors:**
   - Ensure C++17 support
   - Check all dependencies are installed
   - Verify CMake version

### Performance Issues

- Reduce update interval for faster processing
- Lower image resolution for better performance
- Adjust detection sensitivity based on road conditions

## 📁 Project Structure

```
pothole-detection/
├── index.html              # Main web interface
├── styles.css              # CSS styling
├── script.js               # Frontend JavaScript
├── pothole_detector.cpp    # Core detection algorithm
├── web_server.cpp          # Web server implementation
├── CMakeLists.txt          # Build configuration
├── CMakeLists_web.txt      # Web server build config
├── README.md               # This file
└── build/                  # Build output directory
```

## 🤝 Contributing

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Add tests if applicable
5. Submit a pull request

## 📄 License

This project is licensed under the MIT License - see the LICENSE file for details.

## 🙏 Acknowledgments

- OpenCV community for computer vision libraries
- cpp-httplib for the lightweight HTTP server
- Computer vision research community for detection algorithms

## 📞 Support

For issues and questions:
- Create an issue on GitHub
- Check the troubleshooting section
- Review OpenCV documentation

---

**Note**: This system is designed for educational and research purposes. For production use in autonomous vehicles or safety-critical applications, additional testing and validation is required.
