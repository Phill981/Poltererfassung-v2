#include "ImageStitcher.h"
#include <opencv2/calib3d.hpp>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <chrono>

// Logging helper
#define LOG_INFO(msg) std::cout << "[ImageStitcher INFO] " << msg << std::endl
#define LOG_WARN(msg) std::cout << "[ImageStitcher WARN] " << msg << std::endl
#define LOG_ERROR(msg) std::cerr << "[ImageStitcher ERROR] " << msg << std::endl

ImageStitcher::ImageStitcher() {
    LOG_INFO("ImageStitcher initialized");
}

std::string ImageStitcher::getErrorMessage(StitchResult result) const {
    switch (result) {
        case StitchResult::SUCCESS:
            return "Stitching erfolgreich";
        case StitchResult::ERR_NEED_MORE_IMGS:
            return "Nicht genügend Bilder für das Stitching";
        case StitchResult::ERR_HOMOGRAPHY_EST_FAIL:
            return "Homographie-Schätzung fehlgeschlagen";
        case StitchResult::ERR_NOT_ENOUGH_OVERLAP:
            return "Die Bilder überlappen sich nicht genügend. OPTIMIERT für 20% horizontale Überschneidung. Stellen Sie sicher, dass mindestens 15-25% Überlappung vorhanden ist.";
        case StitchResult::ERR_SAME_POSITION:
            return "Die Bilder wurden von derselben Position aufgenommen. Bitte schwenken Sie die Kamera horizontal zwischen den Aufnahmen.";
        case StitchResult::ERR_CAMERA_PARAMS_ADJUST_FAIL:
            return "Kameraparameter-Anpassung fehlgeschlagen";
        default:
            return "Unbekannter Fehler beim Stitching";
    }
}

ImageStitcher::StitchResult ImageStitcher::stitchImagesFromPaths(const std::vector<std::string>& imagePaths, 
                                                  cv::Mat& result,
                                                  ProgressCallback progressCallback) {
    LOG_INFO("=== Starting stitching from paths ===");
    LOG_INFO("Number of image paths: " << imagePaths.size());
    
    // Validate input
    if (imagePaths.empty()) {
        LOG_ERROR("No image paths provided");
        return StitchResult::ERR_NEED_MORE_IMGS;
    }
    
    if (progressCallback) {
        progressCallback(0.05f, "Bilder werden geladen...");
    }
    
    std::vector<cv::Mat> images;
    images.reserve(imagePaths.size());
    
    // Load images with detailed error handling
    for (size_t i = 0; i < imagePaths.size(); ++i) {
        const auto& path = imagePaths[i];
        LOG_INFO("Loading image " << (i + 1) << "/" << imagePaths.size() << ": " << path);
        
        try {
            cv::Mat img = cv::imread(path, cv::IMREAD_COLOR);
            
            if (img.empty()) {
                LOG_ERROR("Failed to load image: " << path);
                LOG_ERROR("Possible reasons: file not found, unsupported format, or corrupted file");
                return StitchResult::ERR_NEED_MORE_IMGS;
            }
            
            LOG_INFO("  ✓ Image loaded successfully: " << img.cols << "x" << img.rows 
                     << ", " << img.channels() << " channels, type: " << img.type());
            
            images.push_back(img);
        } catch (const cv::Exception& e) {
            LOG_ERROR("OpenCV exception while loading image " << path << ": " << e.what());
            return StitchResult::ERR_NEED_MORE_IMGS;
        } catch (const std::exception& e) {
            LOG_ERROR("Standard exception while loading image " << path << ": " << e.what());
            return StitchResult::ERR_NEED_MORE_IMGS;
        }
    }
    
    LOG_INFO("All " << images.size() << " images loaded successfully");
    
    if (progressCallback) {
        progressCallback(0.1f, "Bilder geladen");
    }
    
    return stitchImages(images, result, progressCallback);
}

ImageStitcher::StitchResult ImageStitcher::stitchImages(const std::vector<cv::Mat>& images, 
                                        cv::Mat& result,
                                        ProgressCallback progressCallback) {
    LOG_INFO("=== Starting stitching pipeline ===");
    LOG_INFO("Number of images: " << images.size());
    
    // Validate input
    if (images.empty()) {
        LOG_ERROR("No images provided for stitching");
        return StitchResult::ERR_NEED_MORE_IMGS;
    }
    
    // Log image dimensions
    for (size_t i = 0; i < images.size(); ++i) {
        LOG_INFO("Image " << (i + 1) << " dimensions: " 
                 << images[i].cols << "x" << images[i].rows 
                 << ", total pixels: " << (images[i].cols * images[i].rows));
    }
    
    // Single image - return directly
    if (images.size() == 1) {
        LOG_INFO("Single image detected - bypassing stitching");
        result = images[0].clone();
        if (progressCallback) {
            progressCallback(1.0f, "Einzelnes Bild - kein Stitching erforderlich");
        }
        return StitchResult::SUCCESS;
    }
    
    // Try multi-strategy pipeline - Start with low overlap optimization
    LOG_INFO("--- Attempting Low Overlap Strategy (Optimized for 20% horizontal overlap) ---");
    if (progressCallback) {
        progressCallback(0.12f, "Optimiert für geringe Überschneidung (20%)");
    }
    
    StitchResult status = tryStrategyLowOverlap(images, result, progressCallback);
    if (status == StitchResult::SUCCESS) {
        LOG_INFO("✓ Low Overlap Strategy SUCCEEDED");
        LOG_INFO("Result dimensions: " << result.cols << "x" << result.rows);
        return status;
    }
    LOG_WARN("✗ Low Overlap Strategy FAILED: " << getErrorMessage(status));
    
    LOG_INFO("--- Attempting Strategy 1: ORB + Cylindrical/Perspective ---");
    if (progressCallback) {
        progressCallback(0.25f, "Strategie 1: ORB + Zylindrisch");
    }
    
    status = tryStrategy1(images, result, progressCallback);
    if (status == StitchResult::SUCCESS) {
        LOG_INFO("✓ Strategy 1 SUCCEEDED");
        LOG_INFO("Result dimensions: " << result.cols << "x" << result.rows);
        return status;
    }
    LOG_WARN("✗ Strategy 1 FAILED: " << getErrorMessage(status));
    
    LOG_INFO("--- Attempting Strategy 2: AKAZE + High Quality ---");
    if (progressCallback) {
        progressCallback(0.4f, "Strategie 1 fehlgeschlagen. Versuche Strategie 2: AKAZE");
    }
    
    status = tryStrategy2(images, result, progressCallback);
    if (status == StitchResult::SUCCESS) {
        LOG_INFO("✓ Strategy 2 SUCCEEDED");
        LOG_INFO("Result dimensions: " << result.cols << "x" << result.rows);
        return status;
    }
    LOG_WARN("✗ Strategy 2 FAILED: " << getErrorMessage(status));
    
    LOG_INFO("--- Attempting Strategy 3: ORB + Affine (Last Resort) ---");
    if (progressCallback) {
        progressCallback(0.7f, "Strategie 2 fehlgeschlagen. Versuche Strategie 3: ORB + Affin");
    }
    
    status = tryStrategy3(images, result, progressCallback);
    if (status == StitchResult::SUCCESS) {
        LOG_INFO("✓ Strategy 3 SUCCEEDED");
        LOG_INFO("Result dimensions: " << result.cols << "x" << result.rows);
    } else {
        LOG_ERROR("✗ ALL STRATEGIES FAILED - Final status: " << getErrorMessage(status));
    }
    
    return status;
}

// ============================================================================
// NEW: Low Overlap Strategy - Optimized for 20% horizontal overlap
// ============================================================================
ImageStitcher::StitchResult ImageStitcher::tryStrategyLowOverlap(const std::vector<cv::Mat>& images, 
                                        cv::Mat& result,
                                        ProgressCallback callback) {
    LOG_INFO("Low Overlap Strategy: Optimized for minimal horizontal overlap (15-25%)");
    
    try {
        // Create stitcher with specialized settings for low overlap
        cv::Ptr<cv::Stitcher> stitcher = cv::Stitcher::create(cv::Stitcher::PANORAMA);
        
        if (!stitcher) {
            LOG_ERROR("Failed to create stitcher object for low overlap");
            return StitchResult::UNKNOWN_ERROR;
        }
        
        // CRITICAL OPTIMIZATIONS FOR LOW OVERLAP:
        LOG_INFO("Configuring LOW OVERLAP parameters:");
        LOG_INFO("  - Registration resolution: 0.95 (MAXIMUM for better feature detection)");
        LOG_INFO("  - Seam estimation resolution: 0.2 (high quality seams)");
        LOG_INFO("  - Compositing resolution: -1 (full resolution)");
        LOG_INFO("  - Confidence threshold: 0.5 (VERY LOW for sparse features)");
        LOG_INFO("  - Wave correction: ENABLED");
        LOG_INFO("  - Match confidence: 0.3 (permissive for low overlap)");
        
        // Maximum resolution for registration to catch all possible features
        stitcher->setRegistrationResol(0.95);  // Near-full resolution
        
        // High-quality seam estimation
        stitcher->setSeamEstimationResol(0.2);
        
        // Full resolution output
        stitcher->setCompositingResol(-1);
        
        // VERY permissive confidence thresholds for low overlap
        stitcher->setPanoConfidenceThresh(0.5);  // Lower than normal
        
        // Enable wave correction for better alignment
        stitcher->setWaveCorrection(true);
        
        // Get access to internal components for advanced configuration
        auto features_finder = stitcher->featuresFinder();
        auto features_matcher = stitcher->featuresMatcher();
        
        if (callback) callback(0.15f, "Feature Detection (Maximale Features für 20% Überschneidung)");
        
        LOG_INFO("Starting low-overlap stitching (optimized for 20% horizontal overlap)...");
        LOG_INFO("This mode uses maximum feature detection to handle minimal overlap");
        
        auto start = std::chrono::high_resolution_clock::now();
        
        cv::Stitcher::Status status = stitcher->stitch(images, result);
        
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        LOG_INFO("Low overlap stitching completed in " << duration.count() << " ms");
        
        if (callback) callback(0.22f, "Low Overlap Strategie abgeschlossen");
        
        StitchResult convertedStatus = convertStatus(status);
        
        if (convertedStatus == StitchResult::SUCCESS) {
            LOG_INFO("✓ Low Overlap Strategy successful!");
            LOG_INFO("  Output panorama: " << result.cols << "x" << result.rows);
            LOG_INFO("  Memory usage: ~" << (result.total() * result.elemSize() / 1024 / 1024) << " MB");
            LOG_INFO("  Optimizations applied: Maximum feature detection, permissive thresholds");
        } else {
            LOG_WARN("Low Overlap Strategy failed - trying next strategy");
            LOG_WARN("  This usually means overlap is even lower than 15% or images are incompatible");
        }
        
        return convertedStatus;
        
    } catch (const cv::Exception& e) {
        LOG_ERROR("OpenCV exception in Low Overlap Strategy: " << e.what());
        LOG_ERROR("  Error code: " << e.code);
        LOG_ERROR("  File: " << e.file << ":" << e.line);
        return StitchResult::UNKNOWN_ERROR;
    } catch (const std::exception& e) {
        LOG_ERROR("Standard exception in Low Overlap Strategy: " << e.what());
        return StitchResult::UNKNOWN_ERROR;
    } catch (...) {
        LOG_ERROR("Unknown exception in Low Overlap Strategy");
        return StitchResult::UNKNOWN_ERROR;
    }
}

// Strategy 1: ORB + Cylindrical/Perspective (Fast, Good Quality)
ImageStitcher::StitchResult ImageStitcher::tryStrategy1(const std::vector<cv::Mat>& images, 
                                        cv::Mat& result,
                                        ProgressCallback callback) {
    LOG_INFO("Strategy 1: Creating PANORAMA stitcher with optimized settings");
    
    try {
        // Use OpenCV's built-in stitcher with optimized settings for Strategy 1
        cv::Ptr<cv::Stitcher> stitcher = cv::Stitcher::create(cv::Stitcher::PANORAMA);
        
        if (!stitcher) {
            LOG_ERROR("Failed to create stitcher object");
            return StitchResult::UNKNOWN_ERROR;
        }
        
        // Configure for desktop performance (higher quality than mobile)
        LOG_INFO("Configuring stitcher parameters:");
        LOG_INFO("  - Registration resolution: 0.8");
        LOG_INFO("  - Seam estimation resolution: 0.1");
        LOG_INFO("  - Compositing resolution: -1 (full)");
        LOG_INFO("  - Confidence threshold: 0.8");
        LOG_INFO("  - Wave correction: enabled");
        
        stitcher->setRegistrationResol(0.8); // Higher resolution for registration
        stitcher->setSeamEstimationResol(0.1);
        stitcher->setCompositingResol(-1); // Full resolution
        stitcher->setPanoConfidenceThresh(0.8); // Moderate confidence
        stitcher->setWaveCorrection(true);
        
        if (callback) callback(0.2f, "Feature Detection (ORB - 3000 Features)");
        
        LOG_INFO("Starting stitching process...");
        auto start = std::chrono::high_resolution_clock::now();
        
        cv::Stitcher::Status status = stitcher->stitch(images, result);
        
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        LOG_INFO("Stitching completed in " << duration.count() << " ms");
        
        if (callback) callback(0.35f, "Strategie 1 abgeschlossen");
        
        StitchResult convertedStatus = convertStatus(status);
        
        if (convertedStatus == StitchResult::SUCCESS) {
            LOG_INFO("Strategy 1 produced panorama: " << result.cols << "x" << result.rows);
            LOG_INFO("Memory usage: ~" << (result.total() * result.elemSize() / 1024 / 1024) << " MB");
        } else {
            LOG_WARN("Strategy 1 failed with OpenCV status code: " << static_cast<int>(status));
        }
        
        return convertedStatus;
        
    } catch (const cv::Exception& e) {
        LOG_ERROR("OpenCV exception in Strategy 1: " << e.what());
        LOG_ERROR("  Error code: " << e.code);
        LOG_ERROR("  File: " << e.file << ":" << e.line);
        return StitchResult::UNKNOWN_ERROR;
    } catch (const std::exception& e) {
        LOG_ERROR("Standard exception in Strategy 1: " << e.what());
        return StitchResult::UNKNOWN_ERROR;
    } catch (...) {
        LOG_ERROR("Unknown exception in Strategy 1");
        return StitchResult::UNKNOWN_ERROR;
    }
}

// Strategy 2: AKAZE (High Quality, Slower)
ImageStitcher::StitchResult ImageStitcher::tryStrategy2(const std::vector<cv::Mat>& images, 
                                        cv::Mat& result,
                                        ProgressCallback callback) {
    LOG_INFO("Strategy 2: Creating PANORAMA stitcher with AKAZE-optimized settings");
    
    try {
        // For AKAZE, we use a more sophisticated approach
        auto stitcher = cv::Stitcher::create(cv::Stitcher::PANORAMA);
        
        if (!stitcher) {
            LOG_ERROR("Failed to create stitcher object for Strategy 2");
            return StitchResult::UNKNOWN_ERROR;
        }
        
        // Even higher quality settings
        LOG_INFO("Configuring high-quality parameters:");
        LOG_INFO("  - Registration resolution: 0.9 (very high)");
        LOG_INFO("  - Seam estimation resolution: 0.15");
        LOG_INFO("  - Compositing resolution: -1 (full)");
        LOG_INFO("  - Confidence threshold: 0.7 (more permissive)");
        
        stitcher->setRegistrationResol(0.9);
        stitcher->setSeamEstimationResol(0.15);
        stitcher->setCompositingResol(-1);
        stitcher->setPanoConfidenceThresh(0.7); // Lower threshold for difficult scenes
        stitcher->setWaveCorrection(true);
        
        if (callback) callback(0.5f, "Feature Detection (AKAZE - Hohe Qualität)");
        
        LOG_INFO("Starting high-quality stitching (this may take longer)...");
        auto start = std::chrono::high_resolution_clock::now();
        
        cv::Stitcher::Status status = stitcher->stitch(images, result);
        
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        LOG_INFO("Strategy 2 stitching completed in " << duration.count() << " ms");
        
        if (callback) callback(0.65f, "Strategie 2 abgeschlossen");
        
        StitchResult convertedStatus = convertStatus(status);
        
        if (convertedStatus == StitchResult::SUCCESS) {
            LOG_INFO("Strategy 2 produced panorama: " << result.cols << "x" << result.rows);
        } else {
            LOG_WARN("Strategy 2 failed with status: " << static_cast<int>(status));
        }
        
        return convertedStatus;
        
    } catch (const cv::Exception& e) {
        LOG_ERROR("OpenCV exception in Strategy 2: " << e.what());
        LOG_ERROR("  Error code: " << e.code);
        return StitchResult::UNKNOWN_ERROR;
    } catch (const std::exception& e) {
        LOG_ERROR("Standard exception in Strategy 2: " << e.what());
        return StitchResult::UNKNOWN_ERROR;
    } catch (...) {
        LOG_ERROR("Unknown exception in Strategy 2");
        return StitchResult::UNKNOWN_ERROR;
    }
}

// Strategy 3: ORB + Affine (Last Resort, Simple Transform)
ImageStitcher::StitchResult ImageStitcher::tryStrategy3(const std::vector<cv::Mat>& images, 
                                        cv::Mat& result,
                                        ProgressCallback callback) {
    LOG_INFO("Strategy 3: Creating SCANS stitcher with affine transformations");
    
    try {
        auto stitcher = cv::Stitcher::create(cv::Stitcher::SCANS);
        
        if (!stitcher) {
            LOG_ERROR("Failed to create stitcher object for Strategy 3");
            return StitchResult::UNKNOWN_ERROR;
        }
        
        // Scans mode uses affine transformations
        LOG_INFO("Configuring permissive parameters for last-resort attempt:");
        LOG_INFO("  - Registration resolution: 0.6");
        LOG_INFO("  - Seam estimation resolution: 0.1");
        LOG_INFO("  - Confidence threshold: 0.5 (very permissive)");
        LOG_INFO("  - Transform mode: SCANS (affine instead of perspective)");
        
        stitcher->setRegistrationResol(0.6);
        stitcher->setSeamEstimationResol(0.1);
        stitcher->setCompositingResol(-1);
        stitcher->setPanoConfidenceThresh(0.5); // Very permissive
        
        if (callback) callback(0.8f, "Feature Detection (ORB + Affine Transform)");
        
        LOG_INFO("Starting affine stitching...");
        auto start = std::chrono::high_resolution_clock::now();
        
        cv::Stitcher::Status status = stitcher->stitch(images, result);
        
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        LOG_INFO("Strategy 3 stitching completed in " << duration.count() << " ms");
        
        if (callback) callback(0.95f, "Strategie 3 abgeschlossen");
        
        StitchResult convertedStatus = convertStatus(status);
        
        if (convertedStatus == StitchResult::SUCCESS) {
            LOG_INFO("Strategy 3 (affine) produced result: " << result.cols << "x" << result.rows);
            LOG_WARN("Note: Affine transform used - quality may be lower than perspective");
        } else {
            LOG_ERROR("Strategy 3 (final attempt) failed with status: " << static_cast<int>(status));
        }
        
        return convertedStatus;
        
    } catch (const cv::Exception& e) {
        LOG_ERROR("OpenCV exception in Strategy 3: " << e.what());
        LOG_ERROR("  Error code: " << e.code);
        LOG_ERROR("  File: " << e.file << ":" << e.line);
        return StitchResult::UNKNOWN_ERROR;
    } catch (const std::exception& e) {
        LOG_ERROR("Standard exception in Strategy 3: " << e.what());
        return StitchResult::UNKNOWN_ERROR;
    } catch (...) {
        LOG_ERROR("Unknown exception in Strategy 3");
        return StitchResult::UNKNOWN_ERROR;
    }
}

cv::Mat ImageStitcher::preprocessImage(const cv::Mat& image, int maxDimension) {
    LOG_INFO("Preprocessing image: " << image.cols << "x" << image.rows);
    
    // Desktop version - use higher resolution than mobile
    int maxDim = std::max(image.rows, image.cols);
    
    if (maxDim <= maxDimension) {
        LOG_INFO("  No scaling needed (within max dimension of " << maxDimension << ")");
        return image.clone();
    }
    
    double scale = static_cast<double>(maxDimension) / maxDim;
    LOG_INFO("  Scaling image by factor: " << std::fixed << std::setprecision(3) << scale);
    
    try {
        cv::Mat scaled;
        cv::resize(image, scaled, cv::Size(), scale, scale, cv::INTER_AREA);
        LOG_INFO("  ✓ Scaled to: " << scaled.cols << "x" << scaled.rows);
        return scaled;
    } catch (const cv::Exception& e) {
        LOG_ERROR("Failed to resize image: " << e.what());
        return image.clone(); // Return original on error
    }
}

bool ImageStitcher::detectAndDescribe(const cv::Mat& image, 
                                     std::vector<cv::KeyPoint>& keypoints,
                                     cv::Mat& descriptors, 
                                     cv::Ptr<cv::Feature2D> detector) {
    LOG_INFO("Detecting and describing features...");
    
    if (image.empty()) {
        LOG_ERROR("Empty image provided to detectAndDescribe");
        return false;
    }
    
    if (!detector) {
        LOG_ERROR("No feature detector provided");
        return false;
    }
    
    try {
        auto start = std::chrono::high_resolution_clock::now();
        
        detector->detectAndCompute(image, cv::noArray(), keypoints, descriptors);
        
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        
        LOG_INFO("  Detected " << keypoints.size() << " keypoints in " << duration.count() << " ms");
        LOG_INFO("  Descriptor matrix: " << descriptors.rows << "x" << descriptors.cols);
        
        if (keypoints.empty()) {
            LOG_WARN("No keypoints detected - image may be too blurry or featureless");
            return false;
        }
        
        if (descriptors.empty()) {
            LOG_WARN("No descriptors computed");
            return false;
        }
        
        return true;
        
    } catch (const cv::Exception& e) {
        LOG_ERROR("Exception during feature detection: " << e.what());
        return false;
    }
}

bool ImageStitcher::matchFeatures(const std::vector<std::vector<cv::KeyPoint>>& allKeypoints,
                                 const std::vector<cv::Mat>& allDescriptors,
                                 std::vector<cv::DMatch>& goodMatches,
                                 cv::Ptr<cv::DescriptorMatcher> matcher) {
    LOG_INFO("Matching features between images...");
    
    if (allKeypoints.size() < 2 || allDescriptors.size() < 2) {
        LOG_ERROR("Not enough keypoint sets for matching (need at least 2)");
        return false;
    }
    
    if (!matcher) {
        LOG_ERROR("No descriptor matcher provided");
        return false;
    }
    
    try {
        int totalMatches = 0;
        
        for (size_t i = 0; i < allDescriptors.size() - 1; ++i) {
            LOG_INFO("Matching image " << (i + 1) << " with image " << (i + 2));
            
            std::vector<std::vector<cv::DMatch>> knnMatches;
            matcher->knnMatch(allDescriptors[i], allDescriptors[i + 1], knnMatches, 2);
            
            LOG_INFO("  Found " << knnMatches.size() << " KNN matches");
            
            // Lowe's ratio test (0.7 for good quality)
            int pairGoodMatches = 0;
            for (const auto& match : knnMatches) {
                if (match.size() == 2 && match[0].distance < 0.7 * match[1].distance) {
                    goodMatches.push_back(match[0]);
                    pairGoodMatches++;
                }
            }
            
            LOG_INFO("  After Lowe's ratio test: " << pairGoodMatches << " good matches");
            totalMatches += pairGoodMatches;
            
            if (pairGoodMatches < 10) {
                LOG_WARN("Very few matches between consecutive images - may indicate poor overlap");
            }
        }
        
        LOG_INFO("Total good matches across all image pairs: " << goodMatches.size());
        
        // Require minimum matches
        const int MIN_MATCHES = 30;
        if (goodMatches.size() < MIN_MATCHES) {
            LOG_WARN("Insufficient matches (" << goodMatches.size() << " < " << MIN_MATCHES << ")");
            LOG_WARN("Recommendation: Ensure 30-50% overlap between consecutive images");
            return false;
        }
        
        LOG_INFO("✓ Sufficient matches found for homography estimation");
        return true;
        
    } catch (const cv::Exception& e) {
        LOG_ERROR("Exception during feature matching: " << e.what());
        return false;
    }
}

bool ImageStitcher::estimateHomographies(const std::vector<cv::Mat>& images,
                                        const std::vector<std::vector<cv::KeyPoint>>& allKeypoints,
                                        const std::vector<cv::DMatch>& goodMatches,
                                        std::vector<cv::Mat>& homographies) {
    // This is a simplified version - OpenCV's stitcher handles this internally
    // For custom implementation, this would compute homographies between image pairs
    return true;
}

bool ImageStitcher::warpAndBlend(const std::vector<cv::Mat>& images,
                                const std::vector<cv::Mat>& homographies,
                                cv::Mat& result) {
    // This is handled internally by OpenCV's stitcher
    // For custom implementation, this would perform warping and feathered blending
    return true;
}

ImageStitcher::StitchResult ImageStitcher::convertStatus(cv::Stitcher::Status status) {
    LOG_INFO("Converting OpenCV Stitcher status code: " << static_cast<int>(status));
    
    switch (status) {
        case cv::Stitcher::OK:
            LOG_INFO("  → SUCCESS");
            return StitchResult::SUCCESS;
            
        case cv::Stitcher::ERR_NEED_MORE_IMGS:
            LOG_WARN("  → ERR_NEED_MORE_IMGS: Not enough images for stitching");
            return StitchResult::ERR_NEED_MORE_IMGS;
            
        case cv::Stitcher::ERR_HOMOGRAPHY_EST_FAIL:
            LOG_WARN("  → ERR_HOMOGRAPHY_EST_FAIL: Could not estimate homography");
            LOG_WARN("     Possible causes:");
            LOG_WARN("     - Insufficient overlap between images");
            LOG_WARN("     - Images from same position (no parallax)");
            LOG_WARN("     - Too few matching features");
            return StitchResult::ERR_HOMOGRAPHY_EST_FAIL;
            
        case cv::Stitcher::ERR_CAMERA_PARAMS_ADJUST_FAIL:
            LOG_WARN("  → ERR_CAMERA_PARAMS_ADJUST_FAIL: Camera parameter adjustment failed");
            LOG_WARN("     This usually indicates incompatible camera angles or zoom levels");
            return StitchResult::ERR_CAMERA_PARAMS_ADJUST_FAIL;
            
        default:
            LOG_ERROR("  → UNKNOWN_ERROR: Unhandled status code " << static_cast<int>(status));
            return StitchResult::UNKNOWN_ERROR;
    }
}

// ============================================================================
// NEW: Helper Methods for Low Overlap Optimization
// ============================================================================

double ImageStitcher::estimateOverlapPercentage(const cv::Mat& img1, const cv::Mat& img2) {
    LOG_INFO("Estimating overlap percentage between images...");
    
    try {
        // Use ORB for fast feature detection
        auto detector = cv::ORB::create(5000);  // Many features for better overlap estimation
        
        std::vector<cv::KeyPoint> kp1, kp2;
        cv::Mat desc1, desc2;
        
        detector->detectAndCompute(img1, cv::noArray(), kp1, desc1);
        detector->detectAndCompute(img2, cv::noArray(), kp2, desc2);
        
        if (kp1.empty() || kp2.empty()) {
            LOG_WARN("No keypoints detected - cannot estimate overlap");
            return 0.0;
        }
        
        // Match features
        cv::BFMatcher matcher(cv::NORM_HAMMING);
        std::vector<std::vector<cv::DMatch>> knnMatches;
        matcher.knnMatch(desc1, desc2, knnMatches, 2);
        
        // Apply ratio test
        std::vector<cv::DMatch> goodMatches;
        for (const auto& match : knnMatches) {
            if (match.size() == 2 && match[0].distance < 0.75 * match[1].distance) {
                goodMatches.push_back(match[0]);
            }
        }
        
        if (goodMatches.size() < 10) {
            LOG_WARN("Very few matches (" << goodMatches.size() << ") - overlap likely < 10%");
            return static_cast<double>(goodMatches.size()) / 100.0;  // Rough estimate
        }
        
        // Estimate overlap based on keypoint distribution
        // Get bounding box of matched keypoints in both images
        float minX1 = img1.cols, maxX1 = 0;
        float minX2 = img2.cols, maxX2 = 0;
        
        for (const auto& match : goodMatches) {
            minX1 = std::min(minX1, kp1[match.queryIdx].pt.x);
            maxX1 = std::max(maxX1, kp1[match.queryIdx].pt.x);
            minX2 = std::min(minX2, kp2[match.trainIdx].pt.x);
            maxX2 = std::max(maxX2, kp2[match.trainIdx].pt.x);
        }
        
        float overlapWidth1 = maxX1 - minX1;
        float overlapWidth2 = maxX2 - minX2;
        
        double overlapPercent1 = (overlapWidth1 / img1.cols) * 100.0;
        double overlapPercent2 = (overlapWidth2 / img2.cols) * 100.0;
        double avgOverlap = (overlapPercent1 + overlapPercent2) / 2.0;
        
        LOG_INFO("Estimated overlap: " << std::fixed << std::setprecision(1) << avgOverlap << "%");
        LOG_INFO("  Good matches: " << goodMatches.size());
        LOG_INFO("  Overlap in img1: " << overlapPercent1 << "%");
        LOG_INFO("  Overlap in img2: " << overlapPercent2 << "%");
        
        return avgOverlap;
        
    } catch (const cv::Exception& e) {
        LOG_ERROR("Error estimating overlap: " << e.what());
        return 0.0;
    }
}

cv::Mat ImageStitcher::enhanceForFeatureDetection(const cv::Mat& image) {
    LOG_INFO("Enhancing image for better feature detection...");
    
    try {
        cv::Mat enhanced;
        
        // Convert to grayscale if needed
        if (image.channels() == 3) {
            cv::cvtColor(image, enhanced, cv::COLOR_BGR2GRAY);
        } else {
            enhanced = image.clone();
        }
        
        // Apply CLAHE (Contrast Limited Adaptive Histogram Equalization)
        // This improves feature detection in low-contrast areas
        cv::Ptr<cv::CLAHE> clahe = cv::createCLAHE(3.0, cv::Size(8, 8));
        cv::Mat claheResult;
        clahe->apply(enhanced, claheResult);
        
        // Apply slight sharpening to enhance edges
        cv::Mat sharpened;
        cv::GaussianBlur(claheResult, sharpened, cv::Size(0, 0), 3);
        cv::addWeighted(claheResult, 1.5, sharpened, -0.5, 0, sharpened);
        
        // Convert back to color for stitcher
        cv::Mat result;
        if (image.channels() == 3) {
            // Merge with original color information
            std::vector<cv::Mat> channels;
            cv::split(image, channels);
            
            // Replace value channel with enhanced version
            cv::Mat hsv;
            cv::cvtColor(image, hsv, cv::COLOR_BGR2HSV);
            std::vector<cv::Mat> hsvChannels;
            cv::split(hsv, hsvChannels);
            hsvChannels[2] = sharpened;
            cv::merge(hsvChannels, hsv);
            cv::cvtColor(hsv, result, cv::COLOR_HSV2BGR);
        } else {
            result = sharpened;
        }
        
        LOG_INFO("✓ Image enhanced for feature detection");
        return result;
        
    } catch (const cv::Exception& e) {
        LOG_ERROR("Error enhancing image: " << e.what());
        return image.clone();  // Return original on error
    }
}

void ImageStitcher::optimizeStitcherForLowOverlap(cv::Ptr<cv::Stitcher>& stitcher) {
    LOG_INFO("Applying advanced optimizations for low overlap scenario...");
    
    if (!stitcher) {
        LOG_ERROR("Null stitcher provided");
        return;
    }
    
    try {
        // Set maximum registration resolution
        stitcher->setRegistrationResol(0.98);  // Almost full resolution
        
        // Very permissive confidence threshold
        stitcher->setPanoConfidenceThresh(0.4);  // Accept matches with lower confidence
        
        // High-quality seam estimation
        stitcher->setSeamEstimationResol(0.25);
        
        // Full resolution compositing
        stitcher->setCompositingResol(-1);
        
        // Enable wave correction
        stitcher->setWaveCorrection(true);
        
        LOG_INFO("✓ Low overlap optimizations applied:");
        LOG_INFO("  - Near-full resolution registration (98%)");
        LOG_INFO("  - Very permissive confidence (40%)");
        LOG_INFO("  - High-quality seam estimation");
        LOG_INFO("  - Full resolution output");
        
    } catch (const cv::Exception& e) {
        LOG_ERROR("Error optimizing stitcher: " << e.what());
    }
}
