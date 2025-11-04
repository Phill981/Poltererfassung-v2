#ifndef CAMERAMANAGER_H
#define CAMERAMANAGER_H

#include <opencv2/opencv.hpp>
#include <vector>
#include <string>
#include <memory>

class CameraManager {
public:
    CameraManager();
    ~CameraManager();
    
    std::vector<std::string> getAvailableCameras();
    bool selectCamera(int cameraIndex);
    cv::Mat captureFrame();
    cv::Mat capturePhoto();
    bool savePhoto(const cv::Mat& image, const std::string& filepath);
    void release();
    
    bool isOpened() const;
    int getCurrentCameraIndex() const { return currentCameraIndex; }
    
private:
    cv::VideoCapture camera;
    int currentCameraIndex;
    
    bool testCamera(int index);
};

#endif // CAMERAMANAGER_H
