#ifndef IMAGESTITCHER_H
#define IMAGESTITCHER_H

#include <opencv2/opencv.hpp>
#include <opencv2/stitching.hpp>
#include <opencv2/features2d.hpp>
#include <vector>
#include <string>
#include <functional>

class ImageStitcher {
public:
    ImageStitcher();
    
    enum class StitchResult {
        SUCCESS,
        ERR_NEED_MORE_IMGS,
        ERR_HOMOGRAPHY_EST_FAIL,
        ERR_CAMERA_PARAMS_ADJUST_FAIL,
        ERR_NOT_ENOUGH_OVERLAP,
        ERR_SAME_POSITION,
        UNKNOWN_ERROR
    };
    
    // Callback for progress updates (0.0 to 1.0)
    using ProgressCallback = std::function<void(float progress, const std::string& status)>;
    
    StitchResult stitchImages(const std::vector<cv::Mat>& images, cv::Mat& result, 
                             ProgressCallback progressCallback = nullptr);
    StitchResult stitchImagesFromPaths(const std::vector<std::string>& imagePaths, cv::Mat& result,
                                       ProgressCallback progressCallback = nullptr);
    
    std::string getErrorMessage(StitchResult result) const;
    
private:
    // Multi-strategy stitching
    StitchResult tryStrategyLowOverlap(const std::vector<cv::Mat>& images, cv::Mat& result, ProgressCallback callback); // NEW: Optimized for 20% overlap
    StitchResult tryStrategy1(const std::vector<cv::Mat>& images, cv::Mat& result, ProgressCallback callback);
    StitchResult tryStrategy2(const std::vector<cv::Mat>& images, cv::Mat& result, ProgressCallback callback);
    StitchResult tryStrategy3(const std::vector<cv::Mat>& images, cv::Mat& result, ProgressCallback callback);
    
    // Core pipeline steps
    cv::Mat preprocessImage(const cv::Mat& image, int maxDimension = 1200);
    bool detectAndDescribe(const cv::Mat& image, std::vector<cv::KeyPoint>& keypoints,
                          cv::Mat& descriptors, cv::Ptr<cv::Feature2D> detector);
    bool matchFeatures(const std::vector<std::vector<cv::KeyPoint>>& allKeypoints,
                      const std::vector<cv::Mat>& allDescriptors,
                      std::vector<cv::DMatch>& goodMatches,
                      cv::Ptr<cv::DescriptorMatcher> matcher);
    bool estimateHomographies(const std::vector<cv::Mat>& images,
                            const std::vector<std::vector<cv::KeyPoint>>& allKeypoints,
                            const std::vector<cv::DMatch>& goodMatches,
                            std::vector<cv::Mat>& homographies);
    bool warpAndBlend(const std::vector<cv::Mat>& images,
                     const std::vector<cv::Mat>& homographies,
                     cv::Mat& result);
    
    StitchResult convertStatus(cv::Stitcher::Status status);
    
    // NEW: Performance and quality helpers
    double estimateOverlapPercentage(const cv::Mat& img1, const cv::Mat& img2);
    cv::Mat enhanceForFeatureDetection(const cv::Mat& image);
    void optimizeStitcherForLowOverlap(cv::Ptr<cv::Stitcher>& stitcher);
};

#endif // IMAGESTITCHER_H
