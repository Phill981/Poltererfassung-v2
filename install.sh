#!/bin/bash

# Wood Vision App - Dependency Installation Script
# This script installs all required dependencies for building the application

set -e

echo "========================================="
echo "Wood Vision App - Dependency Installer"
echo "========================================="
echo ""

# Detect OS
if [ -f /etc/os-release ]; then
    . /etc/os-release
    OS=$ID
else
    echo "Cannot detect operating system"
    exit 1
fi

echo "Detected OS: $OS"
echo ""

# Install dependencies based on OS
case $OS in
    ubuntu|debian|linuxmint)
        echo "Installing dependencies for Ubuntu/Debian..."
        sudo apt-get update
        sudo apt-get install -y \
            build-essential \
            cmake \
            pkg-config \
            qt5-default \
            qtbase5-dev \
            libqt5widgets5 \
            libopencv-dev \
            libopencv-contrib-dev \
            python3-pip
        ;;
    
    fedora|rhel|centos)
        echo "Installing dependencies for Fedora/RHEL..."
        sudo dnf install -y \
            gcc-c++ \
            cmake \
            pkg-config \
            qt5-qtbase-devel \
            opencv-devel \
            python3-pip
        ;;
    
    arch|manjaro)
        echo "Installing dependencies for Arch Linux..."
        sudo pacman -Syu --noconfirm \
            base-devel \
            cmake \
            pkg-config \
            qt5-base \
            opencv \
            python-pip
        ;;
    
    opensuse*)
        echo "Installing dependencies for openSUSE..."
        sudo zypper install -y \
            gcc-c++ \
            cmake \
            pkg-config \
            libqt5-qtbase-devel \
            opencv-devel \
            python3-pip
        ;;
    
    *)
        echo "Unsupported operating system: $OS"
        echo "Please install the following packages manually:"
        echo "  - C++ compiler (g++ or clang++)"
        echo "  - CMake (>= 3.16)"
        echo "  - Qt5 (base, widgets)"
        echo "  - OpenCV (>= 4.0 with contrib modules)"
        exit 1
        ;;
esac

echo ""
echo "========================================="
echo "Installation completed successfully!"
echo "========================================="
echo ""
echo "You can now build and run the application:"
echo "  ./start.sh"
echo ""
