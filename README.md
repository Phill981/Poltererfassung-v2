# Wood Vision App

A modern, professional desktop application for wood log detection and analysis using computer vision.

![Version](https://img.shields.io/badge/version-1.0.0-brightgreen)
![Qt](https://img.shields.io/badge/Qt-5.15-green)
![OpenCV](https://img.shields.io/badge/OpenCV-4.x-blue)
![C++](https://img.shields.io/badge/C++-17-orange)

## ✨ Features

### 🎯 Modern Professional UI
- **Dark Theme**: Focused, easy-on-the-eyes interface
- **Sidebar Navigation**: Intuitive access to all features
- **Guided Workflow**: Step-by-step scan process
- **Real-time Feedback**: Progress indicators and status updates

### 📊 Dashboard
- Quick statistics overview (scans today, weekly, totals)
- Volume and accuracy metrics
- Recent scans list for quick access

### 📷 Smart Scanning
- **Multi-step Workflow**: Choose → Analyze → Review → Edit
- **Automatic Stitching**: Combine multiple photos seamlessly
- **AI Detection**: Intelligent log counting and measurement
- **Manual Editing**: Fine-tune results when needed

### 📋 Complete History
- Search and filter past scans
- Detailed view of each scan
- Export capabilities
- Data management

### ⚙️ Customization
- Light/Dark theme options
- Adjustable text sizes
- License management
- App information and support

## 🖥️ System Requirements

### Required Packages

#### macOS (Homebrew)
```bash
brew install qt@5 opencv cmake
```

#### Ubuntu/Debian
```bash
sudo apt-get update
sudo apt-get install -y \
    build-essential \
    cmake \
    qt5-default \
    libqt5widgets5 \
    libopencv-dev \
    pkg-config
```

#### Fedora/RHEL
```bash
sudo dnf install -y \
    gcc-c++ \
    cmake \
    qt5-qtbase-devel \
    opencv-devel
```

### Minimum Requirements
- C++17 compatible compiler (GCC 7+ or Clang 5+)
- CMake 3.16 or higher
- Qt5 (Core, Gui, Widgets)
- OpenCV 4.x

## 🚀 Quick Start

### Using the Start Script
```bash
./start.sh
```

### Manual Build
```bash
# Create build directory
mkdir -p build && cd build

# Configure with CMake
cmake .. -DCMAKE_BUILD_TYPE=Release

# Build
make -j$(nproc)

# Run
./WoodVisionApp
```

## 📖 User Guide

### Initial Setup
1. **First Launch**: App displays loading screen
2. **Activation**: Enter your license key (demo: any 4+ character string)
3. **Dashboard**: Your command center appears

### Creating a Scan

#### Step 1: Choose Pictures
- Click **Scan** in the sidebar
- Select one or more photos of log piles
- Ensure 30%+ overlap for multiple images
- Click **Next: Analyze →**

#### Step 2: Analysis
- App automatically stitches images (if multiple)
- AI detects and counts logs
- Shows progress during processing

#### Step 3: Review Results
- View processed image with detected logs
- Check summary: log count, volume, accuracy
- Options:
  - **Edit Results**: Manual corrections
  - **Save Scan**: Store to history
  - **New Scan**: Start over

#### Step 4: Edit (Optional)
- Click and drag to add log outlines
- Right-click to remove incorrect detections
- Save changes when done

### Viewing History
1. Click **History** in sidebar
2. Search or filter scans by date
3. Double-click any scan for details
4. Export or delete as needed

### Settings
- Access via gear icon at bottom of sidebar
- Change theme (Dark/Light)
- Adjust text size
- View license information
- Contact support

## 📁 Project Structure

```
wood-vision-detector-desktop-ui/
├── CMakeLists.txt              # Build configuration
├── config.json                 # App configuration
├── start.sh                    # Quick start script
├── README.md                   # This file
├── APP_DESIGN.md              # Detailed design documentation
├── QUICKSTART.md              # Quick reference guide
│
├── assets/                     # Application assets
│   ├── logo.png
│   └── logo.svg
│
├── include/                    # Header files
│   ├── MainWindow.h           # Main application window
│   ├── DashboardWidget.h      # Dashboard page
│   ├── ScanWidget.h           # Scan workflow
│   ├── HistoryWidget.h        # History management
│   ├── SettingsWidget.h       # Settings page
│   ├── ActivationWidget.h     # License activation
│   ├── LoadingWidget.h        # Loading screen
│   ├── CameraManager.h        # Camera integration
│   ├── ImageStitcher.h        # Image stitching
│   ├── WoodDetector.h         # Wood detection AI
│   └── ConfigManager.h        # Configuration
│
└── src/                       # Implementation files
    ├── main.cpp
    ├── MainWindow.cpp
    ├── DashboardWidget.cpp
    ├── ScanWidget.cpp
    ├── HistoryWidget.cpp
    ├── SettingsWidget.cpp
    ├── ActivationWidget.cpp
    ├── LoadingWidget.cpp
    ├── CameraManager.cpp
    ├── ImageStitcher.cpp
    ├── WoodDetector.cpp
    └── ConfigManager.cpp
```

## 🎨 Design & Theming

### Color Scheme
- **Accent Color**: #B8D92E (Green-Yellow)
- **Background**: #1A1A1A (Dark)
- **Surface**: #252525
- **Text**: #FFFFFF / #888888

### Typography
- **Font**: Helvetica Neue
- **Sizes**: 12-32pt depending on context
- **Weight**: Regular to Bold

### Components
- **Border Radius**: 8px (buttons), 12px (cards)
- **Spacing**: Consistent 20-30px between sections
- **Buttons**: Minimum 40px height for accessibility

See `APP_DESIGN.md` for complete design documentation.

## 🔧 Technical Details

### Architecture
- **MVC Pattern**: Separation of concerns
- **Qt Widgets**: Modern UI framework
- **OpenCV**: Computer vision processing
- **Smart Pointers**: Automatic memory management
- **Signal/Slot**: Event-driven communication

### Wood Detection Algorithm
1. **Image Preprocessing**: Normalize and enhance
2. **Color Analysis**: HSV color space filtering
3. **Texture Detection**: Laplacian edge detection
4. **Contour Detection**: Find log boundaries
5. **Classification**: Identify and count logs
6. **Volume Estimation**: Calculate volume metrics

### Data Storage
- **Scans**: `~/Pictures/WoodVisionApp/scans/`
- **Settings**: System settings (QSettings)
- **Format**: JPEG images + JSON metadata

## 🐛 Troubleshooting

### Camera Not Detected
```bash
# Check camera permissions (Linux)
ls -l /dev/video*
sudo usermod -a -G video $USER
# Log out and back in
```

### Build Errors
```bash
# Clean build
rm -rf build
mkdir build && cd build
cmake .. && make

# Check dependencies
pkg-config --modversion opencv4
qmake --version
```

### Qt5 Not Found (macOS)
```bash
# Ensure Homebrew Qt5 is linked
brew link qt@5 --force

# Or set CMAKE_PREFIX_PATH
export CMAKE_PREFIX_PATH="/opt/homebrew/opt/qt@5"
```

## 📝 License Activation

For testing and development:
- Any license key with 4+ characters activates the app
- Production would integrate with license validation server

To change license: Settings → License Information → Change License Key

## 🚦 Performance Tips

- Use Release build for best performance
- Hardware acceleration enabled (OpenCV)
- Multi-threaded image processing
- Efficient memory management with smart pointers

## 📚 Documentation

- **README.md** (this file): Overview and setup
- **APP_DESIGN.md**: Comprehensive design documentation
- **QUICKSTART.md**: Quick reference guide
- Code comments: Inline documentation

## 🤝 Support

For issues or questions:
1. Check system requirements
2. Review troubleshooting section
3. Check console logs for errors
4. Contact: support@woodvision.com

## 📈 Changelog

### Version 1.0.0 (2025)
- ✨ Complete UI redesign with modern dark theme
- 📊 New dashboard with statistics
- 🔄 Multi-step scan workflow
- 📋 Comprehensive history management
- ⚙️ Settings and customization options
- 🔐 License activation system
- 📷 Camera integration
- 🖼️ Image stitching
- 🌲 AI-powered wood detection
- 🎨 Configurable themes

## 🎯 Roadmap

Future enhancements planned:
- PDF export and reporting
- Cloud backup integration
- Batch processing
- Advanced analytics
- Team collaboration features
- Mobile companion app
- API for third-party integration

---

**Developed with ❤️ for professional wood industry solutions**

For detailed design information, see [APP_DESIGN.md](APP_DESIGN.md)
