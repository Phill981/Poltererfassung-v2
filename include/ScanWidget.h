#ifndef SCANWIDGET_H
#define SCANWIDGET_H

#include <QWidget>
#include <QStackedWidget>
#include <QPushButton>
#include <QLabel>
#include <QListWidget>
#include <QProgressBar>
#include <QScrollArea>
#include <QDragEnterEvent>
#include <QMimeData>
#include <QFileInfo>
#include <QTabWidget>
#include <QTimer>
#include <QCheckBox>
#include <QHBoxLayout>
#include <opencv2/opencv.hpp>
#include "ImageStitcher.h"
#include "WoodDetector.h"
#include "CameraManager.h"

class FileDragDropArea : public QLabel {
    Q_OBJECT
public:
    explicit FileDragDropArea(QWidget *parent = nullptr);
signals:
    void filesDropped(const QList<QUrl>& urls);
    void clicked();
protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
};

class FileListItemWidget : public QWidget {
    Q_OBJECT
public:
    explicit FileListItemWidget(const QFileInfo& fileInfo, QWidget *parent = nullptr);
signals:
    void removeClicked(QListWidgetItem* item);
private slots:
    void showImagePreview();
private:
    void setupUI(const QFileInfo& fileInfo);
    QString filePath;
};

// Camera Capture Widget
class CameraCaptureWidget : public QWidget {
    Q_OBJECT
public:
    explicit CameraCaptureWidget(CameraManager* camera, QWidget *parent = nullptr);
    ~CameraCaptureWidget();
    QStringList getCapturedPhotos() const { return capturedPhotos; }
    void clearCapturedPhotos();
signals:
    void photoCaptured(const QString& filePath);
private slots:
    void updateCameraFrame();
    void capturePhoto();
    void onCameraError(const QString& error);
private:
    void setupUI();
    void startCamera();
    void stopCamera();
    QString saveFrame(const cv::Mat& frame);
    void addThumbnail(const QString& filePath);
    
    CameraManager* cameraManager;
    QLabel* cameraViewLabel;
    QPushButton* captureButton;
    QLabel* statusLabel;
    QTimer* frameTimer;
    QWidget* thumbnailContainer;
    QHBoxLayout* thumbnailLayout;
    QStringList capturedPhotos;
    bool cameraActive;
    int captureCount;
};

class ChoosePicturesWidget : public QWidget {
    Q_OBJECT
public:
    explicit ChoosePicturesWidget(CameraManager* camera, QWidget *parent = nullptr);
    QStringList getSelectedFiles() const;
    bool shouldStitchImages() const; // NEW: Check if stitching is enabled
    void reset();
signals:
    void nextStep();
private slots:
    void onAddPhotos();
    void onFilesDropped(const QList<QUrl>& urls);
    void onRemovePhoto(QListWidgetItem* item);
    void onPhotoCaptured(const QString& filePath);
    void updateNextButtonState();
private:
    void setupUI();
    void addFiles(const QStringList& files);
    
    QTabWidget* tabWidget;
    QWidget* filePickerTab;
    CameraCaptureWidget* cameraTab;
    QLabel* selectedLabel;
    QListWidget* photoList;
    QPushButton* analyzeButton;
    QCheckBox* stitchingCheckbox; // NEW: Checkbox for stitching
    QStringList selectedFiles;
};

// Step 2: Stitching Process
class StitchingWidget : public QWidget {
    Q_OBJECT
public:
    explicit StitchingWidget(ImageStitcher* stitcher, QWidget *parent = nullptr);
    void startStitching(const QStringList& files);
signals:
    void stitchingComplete(const cv::Mat& stitchedImage);
    void stitchingFailed(const QString& error);
private:
    void setupUI();
    ImageStitcher* imageStitcher;
    QLabel* statusLabel;
    QProgressBar* progressBar;
};

// Step 3: Review Stitched Image
class StitchedImageReviewWidget : public QWidget {
    Q_OBJECT
public:
    explicit StitchedImageReviewWidget(QWidget *parent = nullptr);
    void showStitchedImage(const cv::Mat& image);
signals:
    void proceedToDetection();
    void retryStitching();
private:
    void setupUI();
    QImage cvMatToQImage(const cv::Mat& mat);
    QLabel* imageLabel;
    cv::Mat currentImage;
};

// Step 4: Wood Detection Process
class DetectionWidget : public QWidget {
    Q_OBJECT
public:
    explicit DetectionWidget(WoodDetector* detector, QWidget *parent = nullptr);
    void startDetection(const cv::Mat& stitchedImage);
signals:
    void detectionComplete(const cv::Mat& stitchedImage, const WoodDetectionResult& result);
    void detectionFailed(const QString& error);
private:
    void setupUI();
    WoodDetector* woodDetector;
    QLabel* statusLabel;
    QProgressBar* progressBar;
};

class ReviewResultsWidget : public QWidget {
    Q_OBJECT
public:
    explicit ReviewResultsWidget(QWidget *parent = nullptr);
    void showResults(const cv::Mat& image, const WoodDetectionResult& result);
signals:
    void saveClicked();
    void editClicked();
    void newScanClicked();
private:
    void setupUI();
    QImage cvMatToQImage(const cv::Mat& mat);
    QLabel* imageLabel;
    QLabel* logCountLabel;
    QLabel* volumeLabel;
    QLabel* accuracyLabel;
};

class EditResultsWidget : public QWidget {
    Q_OBJECT
public:
    explicit EditResultsWidget(QWidget *parent = nullptr);
    void setImage(const cv::Mat& image, const WoodDetectionResult& result);
signals:
    void saveEdits();
    void cancelEdits();
private:
    void setupUI();
};

class ScanWidget : public QWidget {
    Q_OBJECT
public:
    explicit ScanWidget(ImageStitcher* stitcher, WoodDetector* detector, QWidget *parent = nullptr);
    void resetToStep1();
signals:
    void scanSaved(const QString& scanId);
private slots:
    void goToStep2();                                          // Select images → Stitching
    void goToStep3(const cv::Mat& stitchedImage);            // Stitching → Review stitched image
    void goToStep4();                                         // Review → Detection
    void goToStep5(const cv::Mat& image, const WoodDetectionResult& result); // Detection → Results
    void handleStitchingError(const QString& error);
    void handleDetectionError(const QString& error);
    void retryStitching();
    void saveScan();
    void startNewScan();
private:
    void setupUI();
    QStackedWidget* stepsStack;
    ChoosePicturesWidget* step1;           // Select images (with camera tab)
    StitchingWidget* step2;                // Stitching process
    StitchedImageReviewWidget* step3;      // Review stitched image
    DetectionWidget* step4;                // Wood detection
    ReviewResultsWidget* step5;            // Final results
    CameraManager* cameraManager;          // Camera for capture
    ImageStitcher* imageStitcher;
    WoodDetector* woodDetector;
    cv::Mat currentStitchedImage;
    WoodDetectionResult currentDetectionResult;
};

#endif // SCANWIDGET_H