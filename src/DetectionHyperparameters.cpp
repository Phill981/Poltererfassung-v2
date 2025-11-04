#include "DetectionHyperparameters.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QDir>
#include <iostream>

// Helper to convert cv::Scalar to JSON array
static QJsonArray scalarToJson(const cv::Scalar& s) {
    return QJsonArray{s[0], s[1], s[2], s.val[3]};
}

// Helper to convert JSON array to cv::Scalar
static cv::Scalar jsonToScalar(const QJsonArray& arr) {
    return cv::Scalar(
        arr.size() > 0 ? arr[0].toDouble() : 0.0,
        arr.size() > 1 ? arr[1].toDouble() : 0.0,
        arr.size() > 2 ? arr[2].toDouble() : 0.0,
        arr.size() > 3 ? arr[3].toDouble() : 0.0
    );
}

DetectionHyperparameters DetectionHyperparameters::fromJson(const QJsonObject& json) {
    DetectionHyperparameters params;
    
    // Preprocessing
    if (json.contains("gaussianKernelSize"))
        params.gaussianKernelSize = json["gaussianKernelSize"].toInt();
    if (json.contains("gaussianSigma"))
        params.gaussianSigma = json["gaussianSigma"].toDouble();
    if (json.contains("useBilateralFilter"))
        params.useBilateralFilter = json["useBilateralFilter"].toBool();
    if (json.contains("bilateralDiameter"))
        params.bilateralDiameter = json["bilateralDiameter"].toInt();
    if (json.contains("bilateralSigmaColor"))
        params.bilateralSigmaColor = json["bilateralSigmaColor"].toDouble();
    if (json.contains("bilateralSigmaSpace"))
        params.bilateralSigmaSpace = json["bilateralSigmaSpace"].toDouble();
    if (json.contains("claheClipLimit"))
        params.claheClipLimit = json["claheClipLimit"].toDouble();
    if (json.contains("claheTileSize"))
        params.claheTileSize = json["claheTileSize"].toInt();
    
    // Color segmentation
    if (json.contains("hsvLowerBound1"))
        params.hsvLowerBound1 = jsonToScalar(json["hsvLowerBound1"].toArray());
    if (json.contains("hsvUpperBound1"))
        params.hsvUpperBound1 = jsonToScalar(json["hsvUpperBound1"].toArray());
    if (json.contains("useSecondaryColorRange"))
        params.useSecondaryColorRange = json["useSecondaryColorRange"].toBool();
    if (json.contains("hsvLowerBound2"))
        params.hsvLowerBound2 = jsonToScalar(json["hsvLowerBound2"].toArray());
    if (json.contains("hsvUpperBound2"))
        params.hsvUpperBound2 = jsonToScalar(json["hsvUpperBound2"].toArray());
    
    // Morphological
    if (json.contains("morphOpeningSize"))
        params.morphOpeningSize = json["morphOpeningSize"].toInt();
    if (json.contains("morphOpeningIterations"))
        params.morphOpeningIterations = json["morphOpeningIterations"].toInt();
    if (json.contains("morphClosingSize"))
        params.morphClosingSize = json["morphClosingSize"].toInt();
    if (json.contains("morphClosingIterations"))
        params.morphClosingIterations = json["morphClosingIterations"].toInt();
    
    // Contour detection
    if (json.contains("minContourArea"))
        params.minContourArea = json["minContourArea"].toDouble();
    if (json.contains("maxContourArea"))
        params.maxContourArea = json["maxContourArea"].toDouble();
    
    // Hough circles
    if (json.contains("useCircularHoughTransform"))
        params.useCircularHoughTransform = json["useCircularHoughTransform"].toBool();
    if (json.contains("cannyThreshold1"))
        params.cannyThreshold1 = json["cannyThreshold1"].toDouble();
    if (json.contains("cannyThreshold2"))
        params.cannyThreshold2 = json["cannyThreshold2"].toDouble();
    if (json.contains("houghDp"))
        params.houghDp = json["houghDp"].toDouble();
    if (json.contains("houghMinDist"))
        params.houghMinDist = json["houghMinDist"].toDouble();
    if (json.contains("houghParam1"))
        params.houghParam1 = json["houghParam1"].toDouble();
    if (json.contains("houghParam2"))
        params.houghParam2 = json["houghParam2"].toDouble();
    if (json.contains("houghMinRadius"))
        params.houghMinRadius = json["houghMinRadius"].toInt();
    if (json.contains("houghMaxRadius"))
        params.houghMaxRadius = json["houghMaxRadius"].toInt();
    
    // Watershed
    if (json.contains("useWatershedSegmentation"))
        params.useWatershedSegmentation = json["useWatershedSegmentation"].toBool();
    if (json.contains("watershedThresholdRatio"))
        params.watershedThresholdRatio = json["watershedThresholdRatio"].toDouble();
    
    // Texture
    if (json.contains("useTextureFiltering"))
        params.useTextureFiltering = json["useTextureFiltering"].toBool();
    if (json.contains("minLaplacianVariance"))
        params.minLaplacianVariance = json["minLaplacianVariance"].toDouble();
    if (json.contains("maxLaplacianVariance"))
        params.maxLaplacianVariance = json["maxLaplacianVariance"].toDouble();
    
    // Volume estimation
    if (json.contains("defaultLogLength"))
        params.defaultLogLength = json["defaultLogLength"].toDouble();
    if (json.contains("pixelsToMeters"))
        params.pixelsToMeters = json["pixelsToMeters"].toDouble();
    if (json.contains("woodDensity"))
        params.woodDensity = json["woodDensity"].toDouble();
    if (json.contains("volumeCorrectionFactor"))
        params.volumeCorrectionFactor = json["volumeCorrectionFactor"].toDouble();
    
    // Confidence
    if (json.contains("minAcceptanceConfidence"))
        params.minAcceptanceConfidence = json["minAcceptanceConfidence"].toDouble();
    if (json.contains("weightColorMatch"))
        params.weightColorMatch = json["weightColorMatch"].toDouble();
    if (json.contains("weightTextureMatch"))
        params.weightTextureMatch = json["weightTextureMatch"].toDouble();
    if (json.contains("weightShapeCircularity"))
        params.weightShapeCircularity = json["weightShapeCircularity"].toDouble();
    if (json.contains("weightSizeConsistency"))
        params.weightSizeConsistency = json["weightSizeConsistency"].toDouble();
    
    // Debug
    if (json.contains("debugMode"))
        params.debugMode = json["debugMode"].toBool();
    if (json.contains("saveIntermediateImages"))
        params.saveIntermediateImages = json["saveIntermediateImages"].toBool();
    if (json.contains("debugOutputPath"))
        params.debugOutputPath = json["debugOutputPath"].toString();
    
    return params;
}

QJsonObject DetectionHyperparameters::toJson() const {
    QJsonObject json;
    
    // Preprocessing
    json["gaussianKernelSize"] = gaussianKernelSize;
    json["gaussianSigma"] = gaussianSigma;
    json["useBilateralFilter"] = useBilateralFilter;
    json["bilateralDiameter"] = bilateralDiameter;
    json["bilateralSigmaColor"] = bilateralSigmaColor;
    json["bilateralSigmaSpace"] = bilateralSigmaSpace;
    json["claheClipLimit"] = claheClipLimit;
    json["claheTileSize"] = claheTileSize;
    
    // Color segmentation
    json["hsvLowerBound1"] = scalarToJson(hsvLowerBound1);
    json["hsvUpperBound1"] = scalarToJson(hsvUpperBound1);
    json["useSecondaryColorRange"] = useSecondaryColorRange;
    json["hsvLowerBound2"] = scalarToJson(hsvLowerBound2);
    json["hsvUpperBound2"] = scalarToJson(hsvUpperBound2);
    
    // Morphological
    json["morphOpeningSize"] = morphOpeningSize;
    json["morphOpeningIterations"] = morphOpeningIterations;
    json["morphClosingSize"] = morphClosingSize;
    json["morphClosingIterations"] = morphClosingIterations;
    json["morphDilationSize"] = morphDilationSize;
    json["morphDilationIterations"] = morphDilationIterations;
    
    // Contour detection
    json["minContourArea"] = minContourArea;
    json["maxContourArea"] = maxContourArea;
    json["contourApproxEpsilon"] = contourApproxEpsilon;
    
    // Hough circles
    json["useCircularHoughTransform"] = useCircularHoughTransform;
    json["cannyThreshold1"] = cannyThreshold1;
    json["cannyThreshold2"] = cannyThreshold2;
    json["houghDp"] = houghDp;
    json["houghMinDist"] = houghMinDist;
    json["houghParam1"] = houghParam1;
    json["houghParam2"] = houghParam2;
    json["houghMinRadius"] = houghMinRadius;
    json["houghMaxRadius"] = houghMaxRadius;
    
    // Watershed
    json["useWatershedSegmentation"] = useWatershedSegmentation;
    json["watershedThresholdRatio"] = watershedThresholdRatio;
    
    // Texture
    json["useTextureFiltering"] = useTextureFiltering;
    json["minLaplacianVariance"] = minLaplacianVariance;
    json["maxLaplacianVariance"] = maxLaplacianVariance;
    json["useGaborFilter"] = useGaborFilter;
    
    // Volume estimation
    json["defaultLogLength"] = defaultLogLength;
    json["pixelsToMeters"] = pixelsToMeters;
    json["woodDensity"] = woodDensity;
    json["volumeCorrectionFactor"] = volumeCorrectionFactor;
    
    // Confidence
    json["minAcceptanceConfidence"] = minAcceptanceConfidence;
    json["weightColorMatch"] = weightColorMatch;
    json["weightTextureMatch"] = weightTextureMatch;
    json["weightShapeCircularity"] = weightShapeCircularity;
    json["weightSizeConsistency"] = weightSizeConsistency;
    
    // Debug
    json["debugMode"] = debugMode;
    json["saveIntermediateImages"] = saveIntermediateImages;
    json["debugOutputPath"] = debugOutputPath;
    
    return json;
}

bool DetectionHyperparameters::loadFromFile(const QString& filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        std::cerr << "Failed to open hyperparameters file: " 
                  << filePath.toStdString() << std::endl;
        return false;
    }
    
    QByteArray data = file.readAll();
    file.close();
    
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull() || !doc.isObject()) {
        std::cerr << "Invalid JSON in hyperparameters file" << std::endl;
        return false;
    }
    
    *this = DetectionHyperparameters::fromJson(doc.object());
    return true;
}

bool DetectionHyperparameters::saveToFile(const QString& filePath) const {
    QJsonDocument doc(toJson());
    
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        std::cerr << "Failed to save hyperparameters file: " 
                  << filePath.toStdString() << std::endl;
        return false;
    }
    
    file.write(doc.toJson(QJsonDocument::Indented));
    file.close();
    return true;
}

void DetectionHyperparameters::resetToDefaults() {
    *this = DetectionHyperparameters();
}

DetectionHyperparameters DetectionHyperparameters::presetHighAccuracy() {
    DetectionHyperparameters params;
    
    // More aggressive preprocessing
    params.gaussianKernelSize = 9;
    params.gaussianSigma = 2.5;
    params.useBilateralFilter = true;
    params.bilateralDiameter = 11;
    
    // Stricter morphology
    params.morphOpeningIterations = 3;
    params.morphClosingIterations = 4;
    
    // More sensitive Hough transform
    params.houghParam2 = 25.0;  // Lower threshold = more circles
    params.houghMinDist = 40.0; // Closer spacing allowed
    
    // Higher confidence threshold
    params.minAcceptanceConfidence = 0.4;
    
    params.useWatershedSegmentation = true;
    params.useTextureFiltering = true;
    
    return params;
}

DetectionHyperparameters DetectionHyperparameters::presetFastProcessing() {
    DetectionHyperparameters params;
    
    // Minimal preprocessing
    params.gaussianKernelSize = 5;
    params.useBilateralFilter = false;
    
    // Fewer iterations
    params.morphOpeningIterations = 1;
    params.morphClosingIterations = 2;
    
    // Simpler detection
    params.useCircularHoughTransform = true;
    params.useWatershedSegmentation = false;
    params.useTextureFiltering = false;
    
    // Lower threshold for speed
    params.minAcceptanceConfidence = 0.25;
    
    return params;
}

DetectionHyperparameters DetectionHyperparameters::presetBalanced() {
    // Return defaults (already balanced)
    return DetectionHyperparameters();
}

DetectionHyperparameters DetectionHyperparameters::presetOutdoor() {
    DetectionHyperparameters params;
    
    // Handle varying lighting
    params.claheClipLimit = 4.0;  // More contrast enhancement
    params.useBilateralFilter = true;
    
    // Wider color range (sunlight variations)
    params.hsvLowerBound1 = cv::Scalar(3, 15, 15);
    params.hsvUpperBound1 = cv::Scalar(35, 255, 255);
    params.useSecondaryColorRange = true;
    
    // More aggressive morphology (shadows, debris)
    params.morphClosingIterations = 4;
    
    // Adapt Hough for outdoor
    params.houghParam2 = 28.0;
    
    return params;
}

DetectionHyperparameters DetectionHyperparameters::presetIndoor() {
    DetectionHyperparameters params;
    
    // Less aggressive preprocessing (controlled lighting)
    params.gaussianKernelSize = 5;
    params.claheClipLimit = 2.0;
    
    // Tighter color range
    params.hsvLowerBound1 = cv::Scalar(8, 25, 30);
    params.hsvUpperBound1 = cv::Scalar(28, 255, 255);
    params.useSecondaryColorRange = false;
    
    // Standard morphology
    params.morphOpeningIterations = 2;
    params.morphClosingIterations = 3;
    
    // Higher quality Hough
    params.houghParam2 = 32.0; // Stricter
    params.houghMinDist = 60.0;
    
    return params;
}

bool DetectionHyperparameters::validate() const {
    return getValidationErrors().isEmpty();
}

QString DetectionHyperparameters::getValidationErrors() const {
    QStringList errors;
    
    // Validate kernel sizes (must be odd and positive)
    if (gaussianKernelSize < 1 || gaussianKernelSize % 2 == 0)
        errors << "gaussianKernelSize must be odd and positive";
    
    if (morphOpeningSize < 1 || morphOpeningSize % 2 == 0)
        errors << "morphOpeningSize must be odd and positive";
    
    if (morphClosingSize < 1 || morphClosingSize % 2 == 0)
        errors << "morphClosingSize must be odd and positive";
    
    // Validate ranges
    if (minContourArea < 0)
        errors << "minContourArea must be non-negative";
    
    if (maxContourArea <= minContourArea)
        errors << "maxContourArea must be greater than minContourArea";
    
    if (houghMinRadius < 0)
        errors << "houghMinRadius must be non-negative";
    
    if (houghMaxRadius <= houghMinRadius)
        errors << "houghMaxRadius must be greater than houghMinRadius";
    
    // Validate confidence weights (should sum to ~1.0)
    double weightSum = weightColorMatch + weightTextureMatch + 
                      weightShapeCircularity + weightSizeConsistency;
    if (std::abs(weightSum - 1.0) > 0.01)
        errors << "Confidence weights should sum to 1.0";
    
    // Validate thresholds
    if (minAcceptanceConfidence < 0.0 || minAcceptanceConfidence > 1.0)
        errors << "minAcceptanceConfidence must be between 0.0 and 1.0";
    
    return errors.join("; ");
}

void DetectionHyperparameters::autoTune(const cv::Mat& sampleImage) {
    if (sampleImage.empty())
        return;
    
    // Analyze image characteristics
    cv::Mat gray;
    cv::cvtColor(sampleImage, gray, cv::COLOR_BGR2GRAY);
    
    // Check brightness
    cv::Scalar meanBrightness = cv::mean(gray);
    double brightness = meanBrightness[0];
    
    // Check contrast
    cv::Scalar meanVal, stdDev;
    cv::meanStdDev(gray, meanVal, stdDev);
    double contrast = stdDev[0];
    
    // Adjust CLAHE based on brightness/contrast
    if (brightness < 80) {
        // Dark image - more enhancement
        claheClipLimit = 4.0;
    } else if (brightness > 180) {
        // Bright image - less enhancement
        claheClipLimit = 2.0;
    }
    
    if (contrast < 30) {
        // Low contrast - need more enhancement
        claheClipLimit += 1.0;
    }
    
    // Check image size - adjust parameters accordingly
    int imageArea = sampleImage.rows * sampleImage.cols;
    
    if (imageArea > 2000 * 2000) {
        // Large image - increase min distances and sizes
        houghMinDist = 80.0;
        minContourArea = 2000.0;
    } else if (imageArea < 800 * 600) {
        // Small image - decrease parameters
        houghMinDist = 30.0;
        minContourArea = 500.0;
    }
    
    // Estimate pixels to meters based on image size
    // Assume average field of view is ~3 meters wide
    double estimatedWidth = 3.0; // meters
    pixelsToMeters = estimatedWidth / sampleImage.cols;
    
    std::cout << "[DetectionHyperparameters] Auto-tuned parameters:" << std::endl;
    std::cout << "  - Brightness: " << brightness << std::endl;
    std::cout << "  - Contrast: " << contrast << std::endl;
    std::cout << "  - CLAHE clip limit: " << claheClipLimit << std::endl;
    std::cout << "  - Hough min distance: " << houghMinDist << std::endl;
    std::cout << "  - Pixels to meters: " << pixelsToMeters << std::endl;
}

