#ifndef DETECTIONHYPERPARAMETERS_H
#define DETECTIONHYPERPARAMETERS_H

#include <opencv2/opencv.hpp>
#include <QJsonObject>
#include <QString>

/**
 * Hyperparameters for wood detection and log counting
 * All parameters are tunable for optimal detection accuracy
 */
class DetectionHyperparameters {
public:
    // ========== Preprocessing Parameters ==========
    
    // Gaussian blur for noise reduction
    int gaussianKernelSize = 7;          // Must be odd: 3, 5, 7, 9, 11
    double gaussianSigma = 2.0;          // Standard deviation
    
    // Bilateral filter (edge-preserving)
    bool useBilateralFilter = true;
    int bilateralDiameter = 9;
    double bilateralSigmaColor = 75.0;
    double bilateralSigmaSpace = 75.0;
    
    // Contrast enhancement
    double claheClipLimit = 3.0;         // CLAHE clip limit
    int claheTileSize = 8;               // CLAHE tile grid size
    
    // ========== Color Segmentation Parameters ==========
    
    // HSV color range for wood detection (brown/tan tones)
    cv::Scalar hsvLowerBound1{5, 20, 20};    // Primary brown range
    cv::Scalar hsvUpperBound1{30, 255, 255};
    
    // Secondary range for darker/reddish wood
    bool useSecondaryColorRange = true;
    cv::Scalar hsvLowerBound2{0, 20, 20};
    cv::Scalar hsvUpperBound2{10, 200, 200};
    
    // LAB color space (alternative/additional)
    bool useLabColorSpace = false;
    cv::Scalar labLowerBound{20, 120, 130};
    cv::Scalar labUpperBound{200, 150, 160};
    
    // ========== Morphological Operations ==========
    
    // Opening (remove noise)
    int morphOpeningSize = 5;
    int morphOpeningIterations = 2;
    
    // Closing (fill gaps)
    int morphClosingSize = 9;
    int morphClosingIterations = 3;
    
    // Dilation (expand regions)
    int morphDilationSize = 3;
    int morphDilationIterations = 1;
    
    // ========== Contour Detection Parameters ==========
    
    // Minimum contour area (pixels) to consider as wood
    double minContourArea = 1000.0;
    
    // Maximum contour area (to filter out entire image)
    double maxContourArea = 500000.0;
    
    // Contour approximation epsilon
    double contourApproxEpsilon = 0.02;
    
    // ========== Log Detection (Circular Hough Transform) ==========
    
    bool useCircularHoughTransform = true;
    
    // Canny edge detection for Hough
    double cannyThreshold1 = 50.0;
    double cannyThreshold2 = 150.0;
    int cannyApertureSize = 3;
    
    // Hough Circle parameters
    double houghDp = 1.5;                // Inverse ratio of accumulator resolution
    double houghMinDist = 50.0;          // Minimum distance between circle centers
    double houghParam1 = 100.0;          // Upper threshold for Canny
    double houghParam2 = 30.0;           // Accumulator threshold (lower = more circles)
    int houghMinRadius = 15;             // Minimum log radius in pixels
    int houghMaxRadius = 300;            // Maximum log radius in pixels
    
    // ========== Watershed Segmentation ==========
    
    bool useWatershedSegmentation = true;
    int watershedDistanceTransformType = cv::DIST_L2;
    int watershedDistanceTransformMaskSize = 5;
    double watershedThresholdRatio = 0.5; // Percentage of max distance
    
    // ========== Texture Analysis ==========
    
    bool useTextureFiltering = true;
    
    // Laplacian variance for texture
    double minLaplacianVariance = 10.0;
    double maxLaplacianVariance = 100.0;
    
    // Gabor filter for wood grain detection
    bool useGaborFilter = false;
    double gaborWavelength = 10.0;
    double gaborOrientation = 0.0;       // Radians
    double gaborPhaseOffset = 0.0;
    double gaborAspectRatio = 0.5;
    double gaborBandwidth = 1.0;
    
    // ========== Machine Learning / Deep Learning ==========
    
    // Path to pre-trained model (optional)
    QString modelPath = "";
    bool useDeepLearning = false;
    
    // Model type: "yolov5", "yolov8", "ssd", "custom"
    QString modelType = "yolov5";
    
    // Detection confidence threshold
    double mlConfidenceThreshold = 0.5;
    
    // NMS (Non-Maximum Suppression) threshold
    double nmsThreshold = 0.4;
    
    // ========== Volume Estimation Parameters ==========
    
    // Average log length (meters) - used when depth not available
    double defaultLogLength = 3.0;
    
    // Conversion: pixels to meters (calibration)
    double pixelsToMeters = 0.01;       // 1 pixel = 0.01 meters (needs calibration)
    
    // Wood density (kg/m³) for weight estimation
    double woodDensity = 600.0;         // Average: 600 kg/m³
    
    // Shape correction factor (logs aren't perfect cylinders)
    double volumeCorrectionFactor = 0.85;
    
    // ========== Confidence Scoring ==========
    
    // Weights for confidence calculation
    double weightColorMatch = 0.3;
    double weightTextureMatch = 0.25;
    double weightShapeCircularity = 0.25;
    double weightSizeConsistency = 0.2;
    
    // Minimum confidence to accept detection
    double minAcceptanceConfidence = 0.3;
    
    // ========== Debug and Visualization ==========
    
    bool debugMode = false;
    bool saveIntermediateImages = false;
    QString debugOutputPath = "/tmp/wood_detection_debug/";
    
    // Visualization colors (BGR)
    cv::Scalar colorDetectedLog{0, 255, 0};      // Green
    cv::Scalar colorRejectedLog{0, 0, 255};      // Red
    cv::Scalar colorLogCenter{255, 0, 0};        // Blue
    int visualizationLineThickness = 2;
    
    // ========== Methods ==========
    
    DetectionHyperparameters() = default;
    
    // Load from JSON
    static DetectionHyperparameters fromJson(const QJsonObject& json);
    
    // Save to JSON
    QJsonObject toJson() const;
    
    // Load from file
    bool loadFromFile(const QString& filePath);
    
    // Save to file
    bool saveToFile(const QString& filePath) const;
    
    // Reset to defaults
    void resetToDefaults();
    
    // Preset configurations
    static DetectionHyperparameters presetHighAccuracy();
    static DetectionHyperparameters presetFastProcessing();
    static DetectionHyperparameters presetBalanced();
    static DetectionHyperparameters presetOutdoor();
    static DetectionHyperparameters presetIndoor();
    
    // Validation
    bool validate() const;
    QString getValidationErrors() const;
    
    // Auto-tune based on image characteristics
    void autoTune(const cv::Mat& sampleImage);
};

#endif // DETECTIONHYPERPARAMETERS_H

