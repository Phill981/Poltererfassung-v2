#include "CameraManager.h"
#include <iostream>
#include <chrono>
#include <thread>

CameraManager::CameraManager() : currentCameraIndex(-1) {
}

CameraManager::~CameraManager() {
    release();
}

std::vector<std::string> CameraManager::getAvailableCameras() {
    std::vector<std::string> cameras;
    
    // Test first 3 camera indices (reduced to minimize delays and errors)
    // On macOS, camera access requires permissions which may cause delays
    for (int i = 0; i < 3; ++i) {
        if (testCamera(i)) {
            cameras.push_back("Camera " + std::to_string(i));
        }
    }
    
    if (cameras.empty()) {
        cameras.push_back("No cameras detected");
    }
    
    return cameras;
}

bool CameraManager::testCamera(int index) {
    try {
        cv::VideoCapture test;
        // Use CAP_ANY to avoid backend-specific issues on macOS
        test.open(index, cv::CAP_ANY);
        
        // Check if opened and release immediately
        bool opened = test.isOpened();
        if (opened) {
            test.release();
        }
        
        return opened;
    } catch (const cv::Exception& e) {
        // Catch OpenCV exceptions to prevent crashes
        return false;
    } catch (...) {
        // Catch any other exceptions
        return false;
    }
}

bool CameraManager::selectCamera(int cameraIndex) {
    release();
    
    try {
        // Use CAP_ANY to avoid backend-specific issues on macOS
        camera.open(cameraIndex, cv::CAP_ANY);
        
        if (!camera.isOpened()) {
            std::cerr << "Failed to open camera " << cameraIndex << std::endl;
            return false;
        }
        
        // Set camera properties for better quality (don't fail if these can't be set)
        camera.set(cv::CAP_PROP_FRAME_WIDTH, 1280);
        camera.set(cv::CAP_PROP_FRAME_HEIGHT, 720);
        camera.set(cv::CAP_PROP_FPS, 30);
        
        currentCameraIndex = cameraIndex;
        
        // Wait for camera to initialize
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        
        return true;
    } catch (const cv::Exception& e) {
        std::cerr << "Exception opening camera: " << e.what() << std::endl;
        release();
        return false;
    } catch (...) {
        std::cerr << "Unknown exception opening camera" << std::endl;
        release();
        return false;
    }
}

cv::Mat CameraManager::captureFrame() {
    if (!camera.isOpened()) {
        return cv::Mat();
    }
    
    try {
        cv::Mat frame;
        bool success = camera.read(frame);
        
        if (!success || frame.empty()) {
            return cv::Mat();
        }
        
        return frame;
    } catch (const cv::Exception& e) {
        std::cerr << "Exception capturing frame: " << e.what() << std::endl;
        return cv::Mat();
    } catch (...) {
        std::cerr << "Unknown exception capturing frame" << std::endl;
        return cv::Mat();
    }
}

cv::Mat CameraManager::capturePhoto() {
    cv::Mat photo = captureFrame();
    
    if (photo.empty()) {
        std::cerr << "Failed to capture photo" << std::endl;
    }
    
    return photo;
}

bool CameraManager::savePhoto(const cv::Mat& image, const std::string& filepath) {
    if (image.empty()) {
        std::cerr << "Cannot save empty image" << std::endl;
        return false;
    }
    
    try {
        cv::imwrite(filepath, image);
        return true;
    } catch (const cv::Exception& e) {
        std::cerr << "Error saving photo: " << e.what() << std::endl;
        return false;
    }
}

void CameraManager::release() {
    if (camera.isOpened()) {
        camera.release();
    }
    currentCameraIndex = -1;
}

bool CameraManager::isOpened() const {
    return camera.isOpened();
}
