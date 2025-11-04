#ifndef WOODDETECTOR_H
#define WOODDETECTOR_H

#include <opencv2/opencv.hpp>
#include "DetectionHyperparameters.h"
#include <vector>
#include <string>

/**
 * Represents a single detected log
 */
struct DetectedLog {
    cv::Point2f center;           // Center point of log
    float radius;                 // Radius in pixels
    double area;                  // Area in square meters
    double volume;                // Volume in cubic meters
    double confidence;            // Detection confidence (0-1)
    cv::Rect boundingBox;         // Bounding rectangle
    std::vector<cv::Point> contour; // Contour points
    cv::Scalar averageColor;      // Average color (BGR)
    double circularity;           // Shape circularity (0-1)
    double textureScore;          // Texture analysis score
};

/**
 * Complete wood detection result
 */
struct WoodDetectionResult {
    bool woodDetected;
    double confidence;
    std::vector<cv::Rect> woodRegions;  // Keep for backward compatibility
    cv::Mat processedImage;
    std::string woodType;
    cv::Scalar dominantColor;
    
    // Enhanced results
    std::vector<DetectedLog> detectedLogs;
    double totalArea;             // Total wood area in m²
    double totalVolume;           // Total volume in m³
    int logCount;                 // Number of logs detected
    
    // Processing info
    double processingTime;        // Time taken in seconds
    std::string algorithmUsed;    // "hough", "watershed", "contours", "hybrid"
};

/**
 * Advanced wood detection using computer vision
 */
class WoodDetector {
public:
    WoodDetector();
    explicit WoodDetector(const DetectionHyperparameters& params);
    
    // Main detection method
    WoodDetectionResult detectWood(const cv::Mat& image);
    WoodDetectionResult analyzeWoodTexture(const cv::Mat& image);
    
    // YOLOv8 ONNX model support
    bool loadYOLOModel(const std::string& modelPath);
    bool isYOLOModelLoaded() const { return yoloModelLoaded; }
    
    // Hyperparameter management
    void setHyperparameters(const DetectionHyperparameters& params);
    DetectionHyperparameters getHyperparameters() const { return hyperparams; }
    void resetHyperparameters() { hyperparams.resetToDefaults(); }
    
    // Load/save hyperparameters
    bool loadHyperparameters(const QString& filePath);
    bool saveHyperparameters(const QString& filePath) const;
    
    // Legacy setters (for backward compatibility)
    void setMinWoodArea(int area);
    void setSensitivity(double sensitivity);
    
private:
    DetectionHyperparameters hyperparams;
    
    // YOLOv8 ONNX Model
    cv::dnn::Net yoloNet;
    bool yoloModelLoaded = false;
    float yoloConfThreshold = 0.45f;  // Confidence threshold
    float yoloNMSThreshold = 0.50f;   // Non-maximum suppression threshold
    int yoloInputSize = 640;          // YOLOv8 input size
    
    // YOLO detection method
    std::vector<DetectedLog> detectLogsYOLO(const cv::Mat& image);
    
    // ========== Preprocessing ==========
    cv::Mat preprocessImage(const cv::Mat& image);
    cv::Mat enhanceContrast(const cv::Mat& image);
    cv::Mat applyBilateralFilter(const cv::Mat& image);
    cv::Mat applyGaussianBlur(const cv::Mat& image);
    
    // ========== Segmentation ==========
    cv::Mat segmentWoodRegions(const cv::Mat& image);
    cv::Mat createColorMask(const cv::Mat& hsvImage);
    cv::Mat applyMorphology(const cv::Mat& mask);
    
    // ========== Log Detection Methods ==========
    
    // Method 1: Circular Hough Transform (best for circular cross-sections)
    std::vector<DetectedLog> detectLogsHoughCircles(const cv::Mat& image, const cv::Mat& mask);
    
    // Method 2: Watershed Segmentation (good for touching logs)
    std::vector<DetectedLog> detectLogsWatershed(const cv::Mat& image, const cv::Mat& mask);
    
    // Method 3: Contour-based Detection (fallback)
    std::vector<DetectedLog> detectLogsContours(const cv::Mat& image, const cv::Mat& mask);
    
    // Hybrid approach combining multiple methods
    std::vector<DetectedLog> detectLogsHybrid(const cv::Mat& image, const cv::Mat& mask);
    
    // ========== Analysis Methods ==========
    
    // Filter and validate detected logs
    std::vector<DetectedLog> filterDetectedLogs(const std::vector<DetectedLog>& logs);
    
    // Remove duplicate/overlapping detections
    std::vector<DetectedLog> removeOverlappingLogs(const std::vector<DetectedLog>& logs);
    
    // Calculate confidence for a single log
    double calculateLogConfidence(const cv::Mat& image, const DetectedLog& log);
    
    // Analyze texture (wood grain detection)
    double analyzeTexture(const cv::Mat& region);
    
    // Calculate circularity of a contour
    double calculateCircularity(const std::vector<cv::Point>& contour);
    
    // Calculate log volume from 2D detection
    double calculateLogVolume(const DetectedLog& log);
    
    // Estimate wood type based on color and texture
    std::string classifyWoodType(const cv::Mat& region, const cv::Scalar& avgColor);
    
    // ========== Utility Methods ==========
    
    cv::Scalar calculateDominantColor(const cv::Mat& region);
    cv::Scalar calculateAverageColor(const cv::Mat& image, const std::vector<cv::Point>& contour);
    
    // Check if region has wood characteristics
    bool hasWoodTexture(const cv::Mat& region);
    bool hasWoodColorRange(const cv::Scalar& color);
    
    // Visualization
    cv::Mat visualizeDetections(const cv::Mat& image, const std::vector<DetectedLog>& logs);
    void drawLog(cv::Mat& image, const DetectedLog& log, const cv::Scalar& color);
    
    // Debug output
    void saveDebugImage(const cv::Mat& image, const std::string& name);
    void logDebugInfo(const std::string& message);
};

#endif // WOODDETECTOR_H
