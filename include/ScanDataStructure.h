#ifndef SCANDATASTRUCTURE_H
#define SCANDATASTRUCTURE_H

#include <QString>
#include <QDateTime>
#include <QJsonObject>
#include <QJsonArray>
#include <QList>
#include <opencv2/opencv.hpp>

// Analysis Edit (Audit Trail Entry)
struct AnalysisEdit {
    QString id;              // UUID
    QDateTime date;          // When edit was made
    QString field;           // "Stämme" | "Fläche" | "Volumen"
    double oldValue;
    double newValue;
    QString note;            // Optional comment
    
    QJsonObject toJson() const;
    static AnalysisEdit fromJson(const QJsonObject& json);
};

// Analysis Result
struct AnalysisResult {
    // AI Results (immutable)
    int detectedStems;
    double detectedArea;        // m²
    double estimatedVolume;     // m³
    double aiConfidence;        // 0.0-1.0 (nullable in JSON)
    QDateTime analysisDate;
    
    // User Corrections (editable)
    int correctedStems;         // -1 = null/not set
    double correctedArea;       // -1 = null/not set
    double correctedVolume;     // -1 = null/not set
    QList<AnalysisEdit> editHistory;
    QDateTime lastEditedAt;     // null if never edited
    
    // Computed properties
    int finalStems() const { return correctedStems >= 0 ? correctedStems : detectedStems; }
    double finalArea() const { return correctedArea >= 0 ? correctedArea : detectedArea; }
    double finalVolume() const { return correctedVolume >= 0 ? correctedVolume : estimatedVolume; }
    bool wasCorrected() const { return correctedStems >= 0 || correctedArea >= 0 || correctedVolume >= 0; }
    
    QJsonObject toJson() const;
    static AnalysisResult fromJson(const QJsonObject& json);
};

// Scan (Root Object)
struct Scan {
    // Core fields
    QString id;                     // UUID
    QString scanName;
    QString location;               // NEW: Location name/description
    QDateTime createdAt;
    QDateTime updatedAt;            // null if never edited
    
    // GPS (optional)
    double latitude;                // -1 = null/not set
    double longitude;               // -1 = null/not set
    
    // Image references
    QStringList sourceImageIDs;     // UUIDs of source images
    QString processedImageID;       // UUID of stitched image
    QString previewImageName;       // "thumbnail.jpg"
    double imageRotation;           // 0, 90, 180, 270
    
    // Analysis data
    AnalysisResult analysis;
    
    // Computed properties
    QString gpsCoordinates() const;
    bool wasEdited() const { return updatedAt.isValid(); }
    
    QJsonObject toJson() const;
    static Scan fromJson(const QJsonObject& json);
};

// Storage Manager for Scans
class ScanStorageManager {
public:
    static ScanStorageManager* instance();
    
    // Save a new scan (creates directory structure and saves images)
    bool saveScan(const Scan& scan, const cv::Mat& stitchedImage, 
                  const cv::Mat& analyzedImage, const QStringList& sourceImagePaths);
    
    // Load all scans from storage
    QList<Scan> loadAllScans();
    
    // Load a specific scan
    Scan loadScan(const QString& scanId);
    
    // Update an existing scan
    bool updateScan(const Scan& scan);
    
    // Delete a scan
    bool deleteScan(const QString& scanId);
    
    // Get image paths for a scan
    QString getStitchedImagePath(const QString& scanId);
    QString getAnalyzedImagePath(const QString& scanId);
    QString getThumbnailPath(const QString& scanId);
    QStringList getSourceImagePaths(const QString& scanId);
    
    // Get base directory
    QString getScansDirectory();
    QString getScanDirectory(const QString& scanId);
    
private:
    ScanStorageManager();
    
    bool ensureDirectoryExists(const QString& path);
    bool saveImage(const cv::Mat& image, const QString& path);
    QString generateUUID();
    
    static ScanStorageManager* m_instance;
    QString baseDirectory;
};

#endif // SCANDATASTRUCTURE_H

