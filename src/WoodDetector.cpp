#include "WoodDetector.h"
#include <iostream>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <QDir>
#include <QFile>

WoodDetector::WoodDetector() 
    : hyperparams() {
    
    // Try to load high-accuracy configuration
    QString configPath = "config_high_accuracy.json";
    if (QFile::exists(configPath)) {
        if (hyperparams.loadFromFile(configPath)) {
            std::cout << "[WoodDetector] Loaded high-accuracy configuration from " 
                      << configPath.toStdString() << std::endl;
            std::cout << "[WoodDetector] Using stricter thresholds for maximum accuracy" << std::endl;
        } else {
            std::cout << "[WoodDetector] Failed to load config, using high-accuracy preset" << std::endl;
            hyperparams = DetectionHyperparameters::presetHighAccuracy();
            
            // Apply even stricter settings for ultra-high accuracy
            hyperparams.minAcceptanceConfidence = 0.55;  // Much higher threshold
            hyperparams.houghParam2 = 40.0;               // Less sensitive Hough
            hyperparams.minContourArea = 2500.0;          // Larger minimum size
            hyperparams.hsvLowerBound1 = cv::Scalar(10, 30, 40);  // Stricter color range
            hyperparams.hsvUpperBound1 = cv::Scalar(25, 220, 200);
            hyperparams.useSecondaryColorRange = false;   // Disable secondary range
            hyperparams.minLaplacianVariance = 15.0;      // Stricter texture
        }
    } else {
        std::cout << "[WoodDetector] Config file not found, using OPTIMIZED real-world preset" << std::endl;
        hyperparams = DetectionHyperparameters::presetHighAccuracy();
        
        // Apply OPTIMIZED settings for real-world wood pile detection
        hyperparams.minAcceptanceConfidence = 0.30;  // Lower confidence threshold for better detection
        hyperparams.houghParam1 = 80.0;               // Canny upper threshold - more sensitive edge detection
        hyperparams.houghParam2 = 20.0;               // Accumulator threshold - more sensitive to find more logs
        hyperparams.minContourArea = 600.0;           // Lower minimum size to catch smaller logs
        hyperparams.maxContourArea = 150000.0;        // Very large max area for big logs
        hyperparams.hsvLowerBound1 = cv::Scalar(5, 10, 20);   // Very wide color range for all wood types
        hyperparams.hsvUpperBound1 = cv::Scalar(35, 255, 255);
        hyperparams.useSecondaryColorRange = true;    // Enable secondary range for better coverage
        hyperparams.hsvLowerBound2 = cv::Scalar(0, 5, 15);    // Additional brown/gray tones
        hyperparams.hsvUpperBound2 = cv::Scalar(20, 230, 220);
        hyperparams.minLaplacianVariance = 3.0;       // Very low texture requirement - wood can be smooth
        hyperparams.maxLaplacianVariance = 800.0;     // Very high max - accept rough textures
        hyperparams.houghMinDist = 35.0;              // Closer spacing - logs can be tightly packed
        hyperparams.houghMinRadius = 12;              // Smaller minimum radius for thinner logs
        hyperparams.houghMaxRadius = 350;             // Larger max for thick logs
        hyperparams.houghDp = 1.2;                    // Inverse ratio of accumulator - slightly more detail
        hyperparams.morphOpeningIterations = 1;       // Minimal noise removal to preserve log edges
        hyperparams.morphClosingIterations = 5;       // More gap filling to connect log parts
        hyperparams.gaussianKernelSize = 5;           // Less blur to keep details
        hyperparams.useWatershedSegmentation = true;  // Enable watershed for better separation
        hyperparams.useCircularHoughTransform = true; // Use Hough for circular detection
        hyperparams.useTextureFiltering = false;      // Disable texture filtering - too restrictive
    }
    
    std::cout << "[WoodDetector] Configuration Summary:" << std::endl;
    std::cout << "  - Min Confidence: " << hyperparams.minAcceptanceConfidence << std::endl;
    std::cout << "  - Hough Threshold: " << hyperparams.houghParam2 << std::endl;
    std::cout << "  - Min Area: " << hyperparams.minContourArea << " pixels" << std::endl;
    std::cout << "  - Min Distance: " << hyperparams.houghMinDist << " pixels" << std::endl;
    
    // Try to load YOLOv8 model if available
    // Use the optimized French wood model
    std::string yoloModelPath = "build_new/best_fr_wood_model.onnx";
    if (QFile::exists(QString::fromStdString(yoloModelPath))) {
        std::cout << "\n[WoodDetector] ✓ Best FR Wood Model found, loading..." << std::endl;
        if (loadYOLOModel(yoloModelPath)) {
            std::cout << "[WoodDetector] ✓ YOLOv8 French Wood Model loaded successfully!" << std::endl;
            std::cout << "[WoodDetector] Using deep learning for high-accuracy detection." << std::endl;
        } else {
            std::cout << "[WoodDetector] Failed to load YOLOv8 model, using classical CV" << std::endl;
        }
    } else {
        std::cout << "\n[WoodDetector] No YOLOv8 model found at: " << yoloModelPath << std::endl;
        std::cout << "[WoodDetector] Using classical computer vision (Hough + Watershed)" << std::endl;
        std::cout << "[WoodDetector] To use the FR model: Run 'python3 convert_model_to_onnx.py'" << std::endl;
    }
}

WoodDetector::WoodDetector(const DetectionHyperparameters& params)
    : hyperparams(params) {
    std::cout << "[WoodDetector] Initialized with custom hyperparameters" << std::endl;
}

void WoodDetector::setHyperparameters(const DetectionHyperparameters& params) {
    hyperparams = params;
    std::cout << "[WoodDetector] Hyperparameters updated" << std::endl;
}

bool WoodDetector::loadHyperparameters(const QString& filePath) {
    return hyperparams.loadFromFile(filePath);
}

bool WoodDetector::saveHyperparameters(const QString& filePath) const {
    return hyperparams.saveToFile(filePath);
}

void WoodDetector::setMinWoodArea(int area) {
    hyperparams.minContourArea = area;
}

void WoodDetector::setSensitivity(double sensitivity) {
    // Map sensitivity (0-1) to detection threshold
    hyperparams.minAcceptanceConfidence = 1.0 - sensitivity;
}

// ============================================================================
// YOLOv8 ONNX Model Support
// ============================================================================

bool WoodDetector::loadYOLOModel(const std::string& modelPath) {
    try {
        std::cout << "[YOLOv8] Loading model from: " << modelPath << std::endl;
        
        // Load the ONNX model
        yoloNet = cv::dnn::readNetFromONNX(modelPath);
        
        if (yoloNet.empty()) {
            std::cerr << "[YOLOv8] Failed to load model" << std::endl;
            yoloModelLoaded = false;
            return false;
        }
        
        // Set backend and target
        yoloNet.setPreferableBackend(cv::dnn::DNN_BACKEND_OPENCV);
        yoloNet.setPreferableTarget(cv::dnn::DNN_TARGET_CPU);
        
        yoloModelLoaded = true;
        std::cout << "[YOLOv8] Model loaded successfully!" << std::endl;
        std::cout << "[YOLOv8] Using CPU backend" << std::endl;
        std::cout << "[YOLOv8] Confidence threshold: " << yoloConfThreshold << std::endl;
        std::cout << "[YOLOv8] NMS threshold: " << yoloNMSThreshold << std::endl;
        
        return true;
    } catch (const cv::Exception& e) {
        std::cerr << "[YOLOv8] Error loading model: " << e.what() << std::endl;
        yoloModelLoaded = false;
        return false;
    }
}

std::vector<DetectedLog> WoodDetector::detectLogsYOLO(const cv::Mat& image) {
    std::vector<DetectedLog> logs;
    
    if (!yoloModelLoaded || image.empty()) {
        return logs;
    }
    
    try {
        std::cout << "[YOLOv8] Running inference..." << std::endl;
        
        // Prepare input blob
        cv::Mat blob;
        cv::dnn::blobFromImage(image, blob, 1.0/255.0, 
                              cv::Size(yoloInputSize, yoloInputSize), 
                              cv::Scalar(), true, false);
        
        // Set input
        yoloNet.setInput(blob);
        
        // Forward pass
        std::vector<cv::Mat> outputs;
        yoloNet.forward(outputs, yoloNet.getUnconnectedOutLayersNames());
        
        // Parse YOLOv8 output
        // YOLOv8 output format: [1, 84, 8400] or [1, num_classes+4, num_anchors]
        // First 4 values are bounding box (x, y, w, h)
        // Rest are class probabilities
        
        if (outputs.empty()) {
            std::cerr << "[YOLOv8] No output from model" << std::endl;
            return logs;
        }
        
        cv::Mat output = outputs[0];
        
        // YOLOv8 output shape: [1, 5, 8400] for 1 class (wood_log)
        // Format: [batch, x+y+w+h+conf, detections]
        
        // Transpose to [8400, 5]
        output = output.reshape(1, output.size[1]);
        cv::transpose(output, output);
        
        float* data = (float*)output.data;
        int rows = output.rows;
        
        std::vector<cv::Rect> boxes;
        std::vector<float> confidences;
        std::vector<int> classIds;
        
        float scaleX = (float)image.cols / (float)yoloInputSize;
        float scaleY = (float)image.rows / (float)yoloInputSize;
        
        std::cout << "[YOLOv8] Processing " << rows << " detections" << std::endl;
        
        for (int i = 0; i < rows; i++) {
            float* row = data + i * output.cols;
            
            // Get bounding box
            float x_center = row[0] * scaleX;
            float y_center = row[1] * scaleY;
            float width = row[2] * scaleX;
            float height = row[3] * scaleY;
            float confidence = row[4];  // Class confidence
            
            // Apply confidence threshold
            if (confidence >= yoloConfThreshold) {
                int left = static_cast<int>(x_center - width / 2);
                int top = static_cast<int>(y_center - height / 2);
                
                boxes.push_back(cv::Rect(left, top, 
                                        static_cast<int>(width), 
                                        static_cast<int>(height)));
                confidences.push_back(confidence);
                classIds.push_back(0);  // Only one class: wood_log
            }
        }
        
        std::cout << "[YOLOv8] Found " << boxes.size() << " candidates before NMS" << std::endl;
        
        // Apply Non-Maximum Suppression
        std::vector<int> indices;
        cv::dnn::NMSBoxes(boxes, confidences, yoloConfThreshold, yoloNMSThreshold, indices);
        
        std::cout << "[YOLOv8] After NMS: " << indices.size() << " detections" << std::endl;
        
        // Convert to DetectedLog format
        for (size_t i = 0; i < indices.size(); i++) {
            int idx = indices[i];
            cv::Rect box = boxes[idx];
            
            // Ensure box is within image bounds
            box.x = std::max(0, box.x);
            box.y = std::max(0, box.y);
            box.width = std::min(box.width, image.cols - box.x);
            box.height = std::min(box.height, image.rows - box.y);
            
            if (box.width <= 0 || box.height <= 0) continue;
            
            DetectedLog log;
            log.center = cv::Point2f(box.x + box.width/2.0f, box.y + box.height/2.0f);
            log.radius = std::min(box.width, box.height) / 2.0f;
            log.boundingBox = box;
            log.confidence = confidences[idx];
            
            // Calculate area (assuming circular cross-section)
            log.area = CV_PI * log.radius * log.radius;
            
            // Extract region for color analysis
            cv::Mat region = image(box);
            log.averageColor = cv::mean(region);
            
            // Estimate circularity (YOLO gives rectangular boxes)
            float aspect_ratio = (float)box.width / (float)box.height;
            log.circularity = 1.0 - std::abs(1.0 - aspect_ratio);  // 1.0 for perfect square
            
            // Texture analysis
            cv::Mat gray;
            cv::cvtColor(region, gray, cv::COLOR_BGR2GRAY);
            log.textureScore = analyzeTexture(gray);
            
            // Volume estimation (simplified)
            log.volume = calculateLogVolume(log);
            
            logs.push_back(log);
            
            std::cout << "[YOLOv8] Log " << i << ": center=(" << log.center.x << "," 
                      << log.center.y << "), radius=" << log.radius 
                      << ", confidence=" << log.confidence << std::endl;
        }
        
        std::cout << "[YOLOv8] Successfully detected " << logs.size() << " wood logs" << std::endl;
        
    } catch (const cv::Exception& e) {
        std::cerr << "[YOLOv8] Error during inference: " << e.what() << std::endl;
    }
    
    return logs;
}

// ============================================================================
// Main Detection Method
// ============================================================================

WoodDetectionResult WoodDetector::detectWood(const cv::Mat& image) {
    auto startTime = std::chrono::high_resolution_clock::now();
    
    WoodDetectionResult result;
    result.woodDetected = false;
    result.confidence = 0.0;
    result.totalArea = 0.0;
    result.totalVolume = 0.0;
    result.logCount = 0;
    
    if (image.empty()) {
        std::cerr << "[WoodDetector] Error: Empty image" << std::endl;
        result.processedImage = image.clone();
        return result;
    }
    
    std::cout << "[WoodDetector] Starting wood detection on " 
              << image.cols << "x" << image.rows << " image" << std::endl;
    
    // Auto-tune hyperparameters if needed
    if (hyperparams.debugMode) {
        hyperparams.autoTune(image);
    }
    
    std::vector<DetectedLog> detectedLogs;
    
    // Try YOLOv8 first if model is loaded
    if (yoloModelLoaded) {
        std::cout << "[WoodDetector] Using YOLOv8 neural network for detection" << std::endl;
        logDebugInfo("Running YOLOv8 inference");
        detectedLogs = detectLogsYOLO(image);
        result.algorithmUsed = "yolov8";
        
        if (detectedLogs.empty()) {
            std::cout << "[WoodDetector] YOLOv8 found no logs, falling back to classical CV" << std::endl;
        }
    }
    
    // Fall back to classical computer vision if YOLO not loaded or found nothing
    if (!yoloModelLoaded || detectedLogs.empty()) {
        std::cout << "[WoodDetector] Using classical computer vision detection" << std::endl;
        
        // Step 1: Preprocessing
        logDebugInfo("Step 1: Preprocessing image");
        cv::Mat preprocessed = preprocessImage(image);
        saveDebugImage(preprocessed, "01_preprocessed");
        
        // Step 2: Segmentation
        logDebugInfo("Step 2: Segmenting wood regions");
        cv::Mat mask = segmentWoodRegions(preprocessed);
        saveDebugImage(mask, "02_segmentation_mask");
        
        if (cv::countNonZero(mask) < hyperparams.minContourArea) {
            std::cout << "[WoodDetector] No significant wood regions found" << std::endl;
        result.processedImage = image.clone();
        return result;
    }
    
        // Step 3: Log Detection (use hybrid approach by default)
        logDebugInfo("Step 3: Detecting individual logs");
        detectedLogs = detectLogsHybrid(image, mask);
        result.algorithmUsed = "hybrid";
    }
    
    // Step 4: Filter and validate detections
    logDebugInfo("Step 4: Filtering and validating detections");
    detectedLogs = filterDetectedLogs(detectedLogs);
    detectedLogs = removeOverlappingLogs(detectedLogs);
    
    std::cout << "[WoodDetector] Detected " << detectedLogs.size() << " logs" << std::endl;
    
    // Step 5: Calculate statistics
    result.detectedLogs = detectedLogs;
    result.logCount = detectedLogs.size();
    
    double totalConfidence = 0.0;
    for (const auto& log : detectedLogs) {
        result.totalArea += log.area;
        result.totalVolume += log.volume;
        totalConfidence += log.confidence;
        
        // Add to woodRegions for backward compatibility
        result.woodRegions.push_back(log.boundingBox);
    }
    
    if (result.logCount > 0) {
        result.woodDetected = true;
        result.confidence = totalConfidence / result.logCount;
        
        // Get dominant color and wood type from largest log
        auto largestLog = *std::max_element(detectedLogs.begin(), detectedLogs.end(),
            [](const DetectedLog& a, const DetectedLog& b) { return a.area < b.area; });
        
        result.dominantColor = largestLog.averageColor;
        
        // Classify wood type
        cv::Mat largestRegion = image(largestLog.boundingBox);
        result.woodType = classifyWoodType(largestRegion, largestLog.averageColor);
    }
    
    // Step 6: Visualization
    result.processedImage = visualizeDetections(image, detectedLogs);
    saveDebugImage(result.processedImage, "06_final_result");
    
    // Calculate processing time
    auto endTime = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = endTime - startTime;
    result.processingTime = elapsed.count();
    result.algorithmUsed = "hybrid";
    
    std::cout << "[WoodDetector] Detection complete in " 
              << result.processingTime << " seconds" << std::endl;
    std::cout << "[WoodDetector] Results: " << result.logCount << " logs, "
              << result.totalArea << " m², " << result.totalVolume << " m³" << std::endl;
    
    return result;
}

WoodDetectionResult WoodDetector::analyzeWoodTexture(const cv::Mat& image) {
    return detectWood(image);
}

// ============================================================================
// Preprocessing Methods
// ============================================================================

cv::Mat WoodDetector::preprocessImage(const cv::Mat& image) {
    cv::Mat processed = image.clone();
    
    // Apply bilateral filter if enabled
    if (hyperparams.useBilateralFilter) {
        processed = applyBilateralFilter(processed);
    }
    
    // Apply Gaussian blur
    processed = applyGaussianBlur(processed);
    
    // Enhance contrast
    processed = enhanceContrast(processed);
    
    return processed;
}

cv::Mat WoodDetector::enhanceContrast(const cv::Mat& image) {
    cv::Mat lab;
    cv::cvtColor(image, lab, cv::COLOR_BGR2Lab);
    
    // Split channels
    std::vector<cv::Mat> labPlanes;
    cv::split(lab, labPlanes);
    
    // Apply CLAHE to L channel
    cv::Ptr<cv::CLAHE> clahe = cv::createCLAHE();
    clahe->setClipLimit(hyperparams.claheClipLimit);
    clahe->setTilesGridSize(cv::Size(hyperparams.claheTileSize, hyperparams.claheTileSize));
    clahe->apply(labPlanes[0], labPlanes[0]);
    
    // Merge back
    cv::Mat enhanced;
    cv::merge(labPlanes, lab);
    cv::cvtColor(lab, enhanced, cv::COLOR_Lab2BGR);
    
    return enhanced;
}

cv::Mat WoodDetector::applyBilateralFilter(const cv::Mat& image) {
    cv::Mat filtered;
    cv::bilateralFilter(image, filtered, 
                       hyperparams.bilateralDiameter,
                       hyperparams.bilateralSigmaColor,
                       hyperparams.bilateralSigmaSpace);
    return filtered;
}

cv::Mat WoodDetector::applyGaussianBlur(const cv::Mat& image) {
    cv::Mat blurred;
    cv::GaussianBlur(image, blurred, 
                    cv::Size(hyperparams.gaussianKernelSize, hyperparams.gaussianKernelSize),
                    hyperparams.gaussianSigma);
    return blurred;
}

// ============================================================================
// Segmentation Methods
// ============================================================================

cv::Mat WoodDetector::segmentWoodRegions(const cv::Mat& image) {
    // Convert to HSV
    cv::Mat hsv;
    cv::cvtColor(image, hsv, cv::COLOR_BGR2HSV);
    
    // Create color mask
    cv::Mat mask = createColorMask(hsv);
    saveDebugImage(mask, "03_color_mask");
    
    // Apply morphological operations
    mask = applyMorphology(mask);
    saveDebugImage(mask, "04_morphology");
    
    return mask;
}

cv::Mat WoodDetector::createColorMask(const cv::Mat& hsvImage) {
    // Primary brown range
    cv::Mat mask1;
    cv::inRange(hsvImage, hyperparams.hsvLowerBound1, hyperparams.hsvUpperBound1, mask1);
    
    // Secondary range (if enabled)
    cv::Mat mask = mask1;
    if (hyperparams.useSecondaryColorRange) {
        cv::Mat mask2;
        cv::inRange(hsvImage, hyperparams.hsvLowerBound2, hyperparams.hsvUpperBound2, mask2);
        cv::bitwise_or(mask1, mask2, mask);
    }
    
    return mask;
}

cv::Mat WoodDetector::applyMorphology(const cv::Mat& mask) {
    cv::Mat result = mask.clone();
    
    // Opening (remove noise)
    if (hyperparams.morphOpeningSize > 0) {
        cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, 
            cv::Size(hyperparams.morphOpeningSize, hyperparams.morphOpeningSize));
        cv::morphologyEx(result, result, cv::MORPH_OPEN, kernel, 
                        cv::Point(-1, -1), hyperparams.morphOpeningIterations);
    }
    
    // Closing (fill gaps)
    if (hyperparams.morphClosingSize > 0) {
        cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, 
            cv::Size(hyperparams.morphClosingSize, hyperparams.morphClosingSize));
        cv::morphologyEx(result, result, cv::MORPH_CLOSE, kernel,
                        cv::Point(-1, -1), hyperparams.morphClosingIterations);
    }
    
    // Dilation (expand regions)
    if (hyperparams.morphDilationSize > 0) {
        cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT,
            cv::Size(hyperparams.morphDilationSize, hyperparams.morphDilationSize));
        cv::dilate(result, result, kernel, cv::Point(-1, -1), 
                  hyperparams.morphDilationIterations);
    }
    
    return result;
}

// ============================================================================
// Log Detection Methods
// ============================================================================

std::vector<DetectedLog> WoodDetector::detectLogsHoughCircles(const cv::Mat& image, const cv::Mat& mask) {
    std::vector<DetectedLog> logs;
    
    // Convert to grayscale
    cv::Mat gray;
    cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);
    
    // Apply mask
    cv::Mat masked;
    gray.copyTo(masked, mask);
    
    // Detect circles using Hough Transform
    std::vector<cv::Vec3f> circles;
    cv::HoughCircles(masked, circles, cv::HOUGH_GRADIENT,
                    hyperparams.houghDp,
                    hyperparams.houghMinDist,
                    hyperparams.houghParam1,
                    hyperparams.houghParam2,
                    hyperparams.houghMinRadius,
                    hyperparams.houghMaxRadius);
    
    std::cout << "[Hough] Detected " << circles.size() << " potential circles" << std::endl;
    
    // Convert circles to DetectedLog objects
    for (const auto& circle : circles) {
        DetectedLog log;
        log.center = cv::Point2f(circle[0], circle[1]);
        log.radius = circle[2];
        
        // Calculate bounding box
        int x = std::max(0, (int)(log.center.x - log.radius));
        int y = std::max(0, (int)(log.center.y - log.radius));
        int w = std::min(image.cols - x, (int)(2 * log.radius));
        int h = std::min(image.rows - y, (int)(2 * log.radius));
        log.boundingBox = cv::Rect(x, y, w, h);
        
        // Calculate area (in pixels, convert to meters)
        double areaPixels = M_PI * log.radius * log.radius;
        log.area = areaPixels * hyperparams.pixelsToMeters * hyperparams.pixelsToMeters;
        
        // Calculate volume
        log.volume = calculateLogVolume(log);
        
        // Get average color
        if (log.boundingBox.width > 0 && log.boundingBox.height > 0) {
            cv::Mat region = image(log.boundingBox);
            log.averageColor = cv::mean(region);
        }
        
        // Texture score
        if (log.boundingBox.width > 0 && log.boundingBox.height > 0) {
            cv::Mat region = image(log.boundingBox);
            log.textureScore = analyzeTexture(region);
        }
        
        // Circularity (perfect circle = 1.0 for Hough)
        log.circularity = 0.95; // Hough circles are by definition circular
        
        // Calculate confidence
        log.confidence = calculateLogConfidence(image, log);
        
        logs.push_back(log);
    }
    
    return logs;
}

std::vector<DetectedLog> WoodDetector::detectLogsWatershed(const cv::Mat& image, const cv::Mat& mask) {
    std::vector<DetectedLog> logs;
    
    if (!hyperparams.useWatershedSegmentation) {
        return logs;
    }
    
    // Distance transform
    cv::Mat dist;
    cv::distanceTransform(mask, dist, hyperparams.watershedDistanceTransformType,
                         hyperparams.watershedDistanceTransformMaskSize);
    
    // Find peaks (foreground markers)
    double maxDist;
    cv::minMaxLoc(dist, nullptr, &maxDist);
    cv::Mat peaks;
    cv::threshold(dist, peaks, maxDist * hyperparams.watershedThresholdRatio, 255, cv::THRESH_BINARY);
    peaks.convertTo(peaks, CV_8U);
    
    // Find connected components
    cv::Mat labels, stats, centroids;
    int nLabels = cv::connectedComponentsWithStats(peaks, labels, stats, centroids);
    
    // Create markers for watershed
    cv::Mat markers = labels.clone();
    markers.convertTo(markers, CV_32S);
    
    // Apply watershed
    cv::Mat imageClone = image.clone();
    cv::watershed(imageClone, markers);
    
    // Extract detected regions
    for (int i = 1; i < nLabels; i++) {
        cv::Mat componentMask = (markers == i);
        
        // Find contour
        std::vector<std::vector<cv::Point>> contours;
        cv::findContours(componentMask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
        
        if (contours.empty()) continue;
        
        DetectedLog log;
        log.contour = contours[0];
        
        // Calculate properties
        double area = cv::contourArea(log.contour);
        if (area < hyperparams.minContourArea) continue;
        
        log.boundingBox = cv::boundingRect(log.contour);
        
        // Fit circle
        cv::Point2f center;
        float radius;
        cv::minEnclosingCircle(log.contour, center, radius);
        log.center = center;
        log.radius = radius;
        
        // Area and volume
        log.area = area * hyperparams.pixelsToMeters * hyperparams.pixelsToMeters;
        log.volume = calculateLogVolume(log);
        
        // Circularity
        log.circularity = calculateCircularity(log.contour);
        
        // Average color
        log.averageColor = calculateAverageColor(image, log.contour);
        
        // Texture
        if (log.boundingBox.width > 0 && log.boundingBox.height > 0) {
            cv::Mat region = image(log.boundingBox);
            log.textureScore = analyzeTexture(region);
        }
        
        // Confidence
        log.confidence = calculateLogConfidence(image, log);
        
        logs.push_back(log);
    }
    
    std::cout << "[Watershed] Detected " << logs.size() << " regions" << std::endl;
    
    return logs;
}

std::vector<DetectedLog> WoodDetector::detectLogsContours(const cv::Mat& image, const cv::Mat& mask) {
    std::vector<DetectedLog> logs;
    
    // Find contours
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(mask.clone(), contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    
    std::cout << "[Contours] Found " << contours.size() << " contours" << std::endl;
    
    for (const auto& contour : contours) {
        double area = cv::contourArea(contour);
        
        // Filter by area
        if (area < hyperparams.minContourArea || area > hyperparams.maxContourArea) {
            continue;
        }
        
        DetectedLog log;
        log.contour = contour;
        log.boundingBox = cv::boundingRect(contour);
        
        // Fit circle
        cv::Point2f center;
        float radius;
        cv::minEnclosingCircle(contour, center, radius);
        log.center = center;
        log.radius = radius;
        
        // Calculate circularity
        log.circularity = calculateCircularity(contour);
        
        // Area and volume
        log.area = area * hyperparams.pixelsToMeters * hyperparams.pixelsToMeters;
        log.volume = calculateLogVolume(log);
        
        // Average color
        log.averageColor = calculateAverageColor(image, contour);
        
        // Texture
        if (log.boundingBox.width > 0 && log.boundingBox.height > 0) {
            cv::Mat region = image(log.boundingBox);
            log.textureScore = analyzeTexture(region);
        }
        
        // Confidence
        log.confidence = calculateLogConfidence(image, log);
        
        logs.push_back(log);
    }
    
    std::cout << "[Contours] Accepted " << logs.size() << " logs after filtering" << std::endl;
    
    return logs;
}

std::vector<DetectedLog> WoodDetector::detectLogsHybrid(const cv::Mat& image, const cv::Mat& mask) {
    std::vector<DetectedLog> allLogs;
    
    // Method 1: Hough Circles (best for clean circular logs)
    if (hyperparams.useCircularHoughTransform) {
        auto houghLogs = detectLogsHoughCircles(image, mask);
        allLogs.insert(allLogs.end(), houghLogs.begin(), houghLogs.end());
    }
    
    // Method 2: Watershed (good for touching/overlapping logs)
    if (hyperparams.useWatershedSegmentation) {
        auto watershedLogs = detectLogsWatershed(image, mask);
        allLogs.insert(allLogs.end(), watershedLogs.begin(), watershedLogs.end());
    }
    
    // Method 3: Contours (fallback for irregular shapes)
    auto contourLogs = detectLogsContours(image, mask);
    allLogs.insert(allLogs.end(), contourLogs.begin(), contourLogs.end());
    
    std::cout << "[Hybrid] Combined " << allLogs.size() << " total detections" << std::endl;
    
    // Remove duplicates
    allLogs = removeOverlappingLogs(allLogs);
    
    std::cout << "[Hybrid] " << allLogs.size() << " unique logs after deduplication" << std::endl;
    
    return allLogs;
}

// ============================================================================
// Analysis and Filtering Methods
// ============================================================================

std::vector<DetectedLog> WoodDetector::filterDetectedLogs(const std::vector<DetectedLog>& logs) {
    std::vector<DetectedLog> filtered;
    
    for (const auto& log : logs) {
        // Filter by confidence (strict threshold)
        if (log.confidence < hyperparams.minAcceptanceConfidence) {
            std::cout << "[Filter] Rejected log (low confidence): " << log.confidence 
                      << " < " << hyperparams.minAcceptanceConfidence << std::endl;
            continue;
        }
        
        // Filter by circularity (very lenient - real stacked logs are rarely perfect circles)
        if (log.circularity < 0.30) {
            std::cout << "[Filter] Rejected log (low circularity): " << log.circularity 
                      << " < 0.30" << std::endl;
            continue;
        }
        
        // Filter by texture (should have wood-like texture)
        if (hyperparams.useTextureFiltering) {
            if (log.textureScore < hyperparams.minLaplacianVariance ||
                log.textureScore > hyperparams.maxLaplacianVariance) {
                std::cout << "[Filter] Rejected log (texture out of range): " 
                          << log.textureScore << std::endl;
                continue;
            }
        }
        
        // Filter by color (more lenient - accept various wood tones)
        // Only reject if clearly not wood-like
        // Commenting out for now - YOLOv8 handles this better
        // if (!hasWoodColorRange(log.averageColor)) {
        //     std::cout << "[Filter] Rejected log (non-wood color)" << std::endl;
        //     continue;
        // }
        
        // Size check - very lenient range for real wood piles
        if (log.radius < hyperparams.houghMinRadius * 0.5) {
            std::cout << "[Filter] Rejected log (too small): radius=" << log.radius 
                      << " < " << (hyperparams.houghMinRadius * 0.5) << std::endl;
            continue;
        }
        
        // Accept much larger logs - very lenient upper bound
        if (log.radius > hyperparams.houghMaxRadius * 1.5) {
            std::cout << "[Filter] Rejected log (too large): radius=" << log.radius 
                      << " > " << (hyperparams.houghMaxRadius * 1.5) << std::endl;
            continue;
        }
        
        filtered.push_back(log);
    }
    
    std::cout << "[Filter] ✓ " << filtered.size() << "/" << logs.size() 
              << " logs passed optimized filtering" << std::endl;
    
    return filtered;
}

std::vector<DetectedLog> WoodDetector::removeOverlappingLogs(const std::vector<DetectedLog>& logs) {
    if (logs.empty()) return logs;
    
    // Sort by confidence (descending)
    std::vector<DetectedLog> sorted = logs;
    std::sort(sorted.begin(), sorted.end(),
        [](const DetectedLog& a, const DetectedLog& b) {
            return a.confidence > b.confidence;
        });
    
    std::vector<DetectedLog> result;
    std::vector<bool> used(sorted.size(), false);
    
    for (size_t i = 0; i < sorted.size(); i++) {
        if (used[i]) continue;
        
        result.push_back(sorted[i]);
        used[i] = true;
        
        // Mark overlapping logs as used
        for (size_t j = i + 1; j < sorted.size(); j++) {
            if (used[j]) continue;
            
            // Calculate distance between centers
            float dx = sorted[i].center.x - sorted[j].center.x;
            float dy = sorted[i].center.y - sorted[j].center.y;
            float dist = std::sqrt(dx * dx + dy * dy);
            
            // Check for overlap
            float minDist = (sorted[i].radius + sorted[j].radius) * 0.5; // 50% overlap threshold
            if (dist < minDist) {
                used[j] = true;
            }
        }
    }
    
    std::cout << "[Deduplication] " << result.size() << "/" << logs.size() 
              << " unique logs" << std::endl;
    
    return result;
}

double WoodDetector::calculateLogConfidence(const cv::Mat& image, const DetectedLog& log) {
    double confidence = 0.0;
    
    // Color match score
    bool colorMatch = hasWoodColorRange(log.averageColor);
    confidence += colorMatch ? hyperparams.weightColorMatch : 0.0;
    
    // Texture score
    double textureNorm = std::min(1.0, log.textureScore / hyperparams.maxLaplacianVariance);
    confidence += textureNorm * hyperparams.weightTextureMatch;
    
    // Shape circularity score
    confidence += log.circularity * hyperparams.weightShapeCircularity;
    
    // Size consistency (prefer medium-sized logs, penalize very small/large)
    double sizeScore = 1.0;
    if (log.radius < hyperparams.houghMinRadius * 1.5) {
        sizeScore = 0.5; // Small log
    } else if (log.radius > hyperparams.houghMaxRadius * 0.8) {
        sizeScore = 0.7; // Large log
    }
    confidence += sizeScore * hyperparams.weightSizeConsistency;
    
    return std::min(1.0, confidence);
}

double WoodDetector::analyzeTexture(const cv::Mat& region) {
    if (region.empty()) return 0.0;
    
    cv::Mat gray;
    if (region.channels() == 3) {
        cv::cvtColor(region, gray, cv::COLOR_BGR2GRAY);
    } else {
        gray = region.clone();
    }
    
    // Laplacian variance
    cv::Mat laplacian;
    cv::Laplacian(gray, laplacian, CV_64F);
    
    cv::Scalar mean, stddev;
    cv::meanStdDev(laplacian, mean, stddev);
    
    return stddev[0];
}

double WoodDetector::calculateCircularity(const std::vector<cv::Point>& contour) {
    double area = cv::contourArea(contour);
    double perimeter = cv::arcLength(contour, true);
    
    if (perimeter == 0) return 0.0;
    
    // Circularity = 4π * area / perimeter²
    // Perfect circle = 1.0
    double circularity = (4.0 * M_PI * area) / (perimeter * perimeter);
    
    return std::min(1.0, circularity);
}

double WoodDetector::calculateLogVolume(const DetectedLog& log) {
    // Volume = π * r² * length
    double radiusMeters = log.radius * hyperparams.pixelsToMeters;
    double volume = M_PI * radiusMeters * radiusMeters * hyperparams.defaultLogLength;
    
    // Apply correction factor
    volume *= hyperparams.volumeCorrectionFactor;
    
    return volume;
}

std::string WoodDetector::classifyWoodType(const cv::Mat& region, const cv::Scalar& avgColor) {
    double b = avgColor[0];
    double g = avgColor[1];
    double r = avgColor[2];
    
    double brightness = (r + g + b) / 3.0;
    double redness = r - (g + b) / 2.0;
    
    if (brightness < 70) {
        return "Dunkles Holz (Nussbaum/Eiche)";
    } else if (brightness < 110) {
        if (redness > 20) {
            return "Rötliches Holz (Kirsche/Mahagoni)";
        }
        return "Mittleres Holz (Buche/Esche)";
    } else if (brightness < 150) {
        return "Mittelhelles Holz (Ahorn/Lärche)";
    } else {
        return "Helles Holz (Kiefer/Birke/Fichte)";
    }
}

// ============================================================================
// Utility Methods
// ============================================================================

cv::Scalar WoodDetector::calculateDominantColor(const cv::Mat& region) {
    return cv::mean(region);
}

cv::Scalar WoodDetector::calculateAverageColor(const cv::Mat& image, const std::vector<cv::Point>& contour) {
    cv::Mat mask = cv::Mat::zeros(image.size(), CV_8U);
    cv::drawContours(mask, std::vector<std::vector<cv::Point>>{contour}, 0, cv::Scalar(255), -1);
    return cv::mean(image, mask);
}

bool WoodDetector::hasWoodTexture(const cv::Mat& region) {
    double variance = analyzeTexture(region);
    return variance >= hyperparams.minLaplacianVariance && 
           variance <= hyperparams.maxLaplacianVariance;
}

bool WoodDetector::hasWoodColorRange(const cv::Scalar& color) {
    double b = color[0];
    double g = color[1];
    double r = color[2];
    
    // Wood colors: R >= G >= B (brownish tones)
    bool brownish = r >= g && g >= b;
    
    // Check reasonable brightness
    double brightness = (r + g + b) / 3.0;
    bool goodBrightness = brightness > 30 && brightness < 220;
    
    // Minimum color difference (not grayscale)
    bool hasColor = (r - b) > 10;
    
    return (brownish || (r > g * 1.1)) && goodBrightness && hasColor;
}

// ============================================================================
// Visualization Methods
// ============================================================================

cv::Mat WoodDetector::visualizeDetections(const cv::Mat& image, const std::vector<DetectedLog>& logs) {
    cv::Mat result = image.clone();
    
    for (const auto& log : logs) {
        drawLog(result, log, hyperparams.colorDetectedLog);
    }
    
    // Add info text
    std::string info = "Logs: " + std::to_string(logs.size());
    cv::putText(result, info, cv::Point(20, 40),
               cv::FONT_HERSHEY_SIMPLEX, 1.2, cv::Scalar(0, 255, 0), 3);
    
    return result;
}

void WoodDetector::drawLog(cv::Mat& image, const DetectedLog& log, const cv::Scalar& color) {
    // Draw circle
    cv::circle(image, log.center, (int)log.radius, color, 
              hyperparams.visualizationLineThickness);
    
    // Draw center point
    cv::circle(image, log.center, 4, hyperparams.colorLogCenter, -1);
    
    // Draw bounding box
    cv::rectangle(image, log.boundingBox, color, 1);
    
    // Add text label
    std::string label = std::to_string((int)(log.confidence * 100)) + "%";
    cv::Point textPos(log.boundingBox.x, log.boundingBox.y - 5);
    cv::putText(image, label, textPos, cv::FONT_HERSHEY_SIMPLEX, 
               0.6, color, 2);
}

void WoodDetector::saveDebugImage(const cv::Mat& image, const std::string& name) {
    if (!hyperparams.debugMode || !hyperparams.saveIntermediateImages) {
        return;
    }
    
    // Create debug directory
    QDir dir;
    if (!dir.exists(hyperparams.debugOutputPath)) {
        dir.mkpath(hyperparams.debugOutputPath);
    }
    
    std::string path = hyperparams.debugOutputPath.toStdString() + "/" + name + ".jpg";
    cv::imwrite(path, image);
}

void WoodDetector::logDebugInfo(const std::string& message) {
    if (hyperparams.debugMode) {
        std::cout << "[WoodDetector DEBUG] " << message << std::endl;
    }
}
