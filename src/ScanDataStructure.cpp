#include "ScanDataStructure.h"
#include "DatabaseManager.h"
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QStandardPaths>
#include <QUuid>
#include <QDebug>
#include <opencv2/imgcodecs.hpp>

// AnalysisEdit implementation
QJsonObject AnalysisEdit::toJson() const {
    QJsonObject json;
    json["id"] = id;
    json["date"] = date.toString(Qt::ISODate);
    json["field"] = field;
    json["oldValue"] = oldValue;
    json["newValue"] = newValue;
    json["note"] = note.isNull() ? QJsonValue() : QJsonValue(note);
    return json;
}

AnalysisEdit AnalysisEdit::fromJson(const QJsonObject& json) {
    AnalysisEdit edit;
    edit.id = json["id"].toString();
    edit.date = QDateTime::fromString(json["date"].toString(), Qt::ISODate);
    edit.field = json["field"].toString();
    edit.oldValue = json["oldValue"].toDouble();
    edit.newValue = json["newValue"].toDouble();
    edit.note = json["note"].isNull() ? QString() : json["note"].toString();
    return edit;
}

// AnalysisResult implementation
QJsonObject AnalysisResult::toJson() const {
    QJsonObject json;
    
    // AI results
    json["detectedStems"] = detectedStems;
    json["detectedArea"] = detectedArea;
    json["estimatedVolume"] = estimatedVolume;
    json["aiConfidence"] = aiConfidence >= 0 ? QJsonValue(aiConfidence) : QJsonValue();
    json["analysisDate"] = analysisDate.toString(Qt::ISODate);
    
    // User corrections
    json["correctedStems"] = correctedStems >= 0 ? QJsonValue(correctedStems) : QJsonValue();
    json["correctedArea"] = correctedArea >= 0 ? QJsonValue(correctedArea) : QJsonValue();
    json["correctedVolume"] = correctedVolume >= 0 ? QJsonValue(correctedVolume) : QJsonValue();
    
    // Edit history
    QJsonArray historyArray;
    for (const auto& edit : editHistory) {
        historyArray.append(edit.toJson());
    }
    json["editHistory"] = historyArray;
    
    json["lastEditedAt"] = lastEditedAt.isValid() ? QJsonValue(lastEditedAt.toString(Qt::ISODate)) : QJsonValue();
    
    return json;
}

AnalysisResult AnalysisResult::fromJson(const QJsonObject& json) {
    AnalysisResult result;
    
    // AI results
    result.detectedStems = json["detectedStems"].toInt();
    result.detectedArea = json["detectedArea"].toDouble();
    result.estimatedVolume = json["estimatedVolume"].toDouble();
    result.aiConfidence = json["aiConfidence"].isNull() ? -1.0 : json["aiConfidence"].toDouble();
    result.analysisDate = QDateTime::fromString(json["analysisDate"].toString(), Qt::ISODate);
    
    // User corrections
    result.correctedStems = json["correctedStems"].isNull() ? -1 : json["correctedStems"].toInt();
    result.correctedArea = json["correctedArea"].isNull() ? -1.0 : json["correctedArea"].toDouble();
    result.correctedVolume = json["correctedVolume"].isNull() ? -1.0 : json["correctedVolume"].toDouble();
    
    // Edit history
    QJsonArray historyArray = json["editHistory"].toArray();
    for (const QJsonValue& value : historyArray) {
        result.editHistory.append(AnalysisEdit::fromJson(value.toObject()));
    }
    
    result.lastEditedAt = json["lastEditedAt"].isNull() ? QDateTime() : 
                          QDateTime::fromString(json["lastEditedAt"].toString(), Qt::ISODate);
    
    return result;
}

// Scan implementation
QString Scan::gpsCoordinates() const {
    if (latitude < -90 || longitude < -180) {
        return QString();
    }
    return QString("%1° N, %2° E").arg(latitude, 0, 'f', 6).arg(longitude, 0, 'f', 6);
}

QJsonObject Scan::toJson() const {
    QJsonObject json;
    
    json["id"] = id;
    json["scanName"] = scanName;
    json["location"] = location.isNull() ? QJsonValue() : QJsonValue(location);
    json["createdAt"] = createdAt.toString(Qt::ISODate);
    json["updatedAt"] = updatedAt.isValid() ? QJsonValue(updatedAt.toString(Qt::ISODate)) : QJsonValue();
    
    // GPS
    json["latitude"] = latitude >= -90 ? QJsonValue(latitude) : QJsonValue();
    json["longitude"] = longitude >= -180 ? QJsonValue(longitude) : QJsonValue();
    
    // Images
    QJsonArray sourceArray;
    for (const QString& sourceId : sourceImageIDs) {
        sourceArray.append(sourceId);
    }
    json["sourceImageIDs"] = sourceArray;
    json["processedImageID"] = processedImageID.isEmpty() ? QJsonValue() : QJsonValue(processedImageID);
    json["previewImageName"] = previewImageName.isEmpty() ? QJsonValue() : QJsonValue(previewImageName);
    json["imageRotation"] = imageRotation;
    
    // Analysis
    json["analysis"] = analysis.toJson();
    
    return json;
}

Scan Scan::fromJson(const QJsonObject& json) {
    Scan scan;
    
    scan.id = json["id"].toString();
    scan.scanName = json["scanName"].toString();
    scan.location = json["location"].isNull() ? QString() : json["location"].toString();
    scan.createdAt = QDateTime::fromString(json["createdAt"].toString(), Qt::ISODate);
    scan.updatedAt = json["updatedAt"].isNull() ? QDateTime() : 
                     QDateTime::fromString(json["updatedAt"].toString(), Qt::ISODate);
    
    // GPS
    scan.latitude = json["latitude"].isNull() ? -999.0 : json["latitude"].toDouble();
    scan.longitude = json["longitude"].isNull() ? -999.0 : json["longitude"].toDouble();
    
    // Images
    QJsonArray sourceArray = json["sourceImageIDs"].toArray();
    for (const QJsonValue& value : sourceArray) {
        scan.sourceImageIDs.append(value.toString());
    }
    scan.processedImageID = json["processedImageID"].toString();
    scan.previewImageName = json["previewImageName"].toString();
    scan.imageRotation = json["imageRotation"].toDouble();
    
    // Analysis
    scan.analysis = AnalysisResult::fromJson(json["analysis"].toObject());
    
    return scan;
}

// ScanStorageManager implementation
ScanStorageManager* ScanStorageManager::m_instance = nullptr;

ScanStorageManager::ScanStorageManager() {
    // Use Documents/PolterScans for storage
    QString documentsPath = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    baseDirectory = documentsPath + "/PolterScans";
    
    ensureDirectoryExists(baseDirectory);
    
    qDebug() << "[ScanStorage] Initialized with base directory:" << baseDirectory;
}

ScanStorageManager* ScanStorageManager::instance() {
    if (!m_instance) {
        m_instance = new ScanStorageManager();
    }
    return m_instance;
}

QString ScanStorageManager::getScansDirectory() {
    return baseDirectory;
}

QString ScanStorageManager::getScanDirectory(const QString& scanId) {
    return baseDirectory + "/" + scanId;
}

QString ScanStorageManager::getStitchedImagePath(const QString& scanId) {
    return getScanDirectory(scanId) + "/stitched.jpg";
}

QString ScanStorageManager::getAnalyzedImagePath(const QString& scanId) {
    return getScanDirectory(scanId) + "/analyzed.jpg";
}

QString ScanStorageManager::getThumbnailPath(const QString& scanId) {
    return getScanDirectory(scanId) + "/thumbnail.jpg";
}

QStringList ScanStorageManager::getSourceImagePaths(const QString& scanId) {
    QStringList paths;
    QDir scanDir(getScanDirectory(scanId));
    
    QStringList filters;
    filters << "source_*.jpg";
    QFileInfoList files = scanDir.entryInfoList(filters, QDir::Files, QDir::Name);
    
    for (const QFileInfo& fileInfo : files) {
        paths.append(fileInfo.absoluteFilePath());
    }
    
    return paths;
}

bool ScanStorageManager::ensureDirectoryExists(const QString& path) {
    QDir dir;
    if (!dir.exists(path)) {
        if (dir.mkpath(path)) {
            qDebug() << "[ScanStorage] Created directory:" << path;
            return true;
        } else {
            qCritical() << "[ScanStorage] Failed to create directory:" << path;
            return false;
        }
    }
    return true;
}

QString ScanStorageManager::generateUUID() {
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

bool ScanStorageManager::saveImage(const cv::Mat& image, const QString& path) {
    if (image.empty()) {
        qWarning() << "[ScanStorage] Cannot save empty image to:" << path;
        return false;
    }
    
    try {
        std::vector<int> params;
        params.push_back(cv::IMWRITE_JPEG_QUALITY);
        params.push_back(95); // High quality
        
        bool success = cv::imwrite(path.toStdString(), image, params);
        
        if (success) {
            qDebug() << "[ScanStorage] Saved image:" << path << "(" << image.cols << "x" << image.rows << ")";
        } else {
            qCritical() << "[ScanStorage] Failed to save image:" << path;
        }
        
        return success;
    } catch (const cv::Exception& e) {
        qCritical() << "[ScanStorage] OpenCV exception saving image:" << e.what();
        return false;
    }
}

bool ScanStorageManager::saveScan(const Scan& scan, const cv::Mat& stitchedImage, 
                                  const cv::Mat& analyzedImage, const QStringList& sourceImagePaths) {
    qDebug() << "[ScanStorage] === Saving scan ===" << scan.id;
    qDebug() << "[ScanStorage] Scan name:" << scan.scanName;
    qDebug() << "[ScanStorage] Source images:" << sourceImagePaths.size();
    
    // Create scan directory
    QString scanDir = getScanDirectory(scan.id);
    if (!ensureDirectoryExists(scanDir)) {
        return false;
    }
    
    // Save stitched image
    if (!stitchedImage.empty()) {
        if (!saveImage(stitchedImage, getStitchedImagePath(scan.id))) {
            qCritical() << "[ScanStorage] Failed to save stitched image";
            return false;
        }
    }
    
    // Save analyzed image
    if (!analyzedImage.empty()) {
        if (!saveImage(analyzedImage, getAnalyzedImagePath(scan.id))) {
            qWarning() << "[ScanStorage] Failed to save analyzed image (continuing)";
        }
    }
    
    // Save thumbnail (scaled version of stitched)
    if (!stitchedImage.empty()) {
        cv::Mat thumbnail;
        double scale = std::min(400.0 / stitchedImage.cols, 300.0 / stitchedImage.rows);
        if (scale < 1.0) {
            cv::resize(stitchedImage, thumbnail, cv::Size(), scale, scale, cv::INTER_AREA);
        } else {
            thumbnail = stitchedImage;
        }
        saveImage(thumbnail, getThumbnailPath(scan.id));
    }
    
    // Copy source images
    for (int i = 0; i < sourceImagePaths.size(); ++i) {
        QString sourcePath = sourceImagePaths[i];
        QString destPath = scanDir + QString("/source_%1.jpg").arg(i, 3, 10, QChar('0'));
        
        if (!QFile::copy(sourcePath, destPath)) {
            qWarning() << "[ScanStorage] Failed to copy source image:" << sourcePath;
        } else {
            qDebug() << "[ScanStorage] Copied source image" << i << "to" << destPath;
        }
    }
    
    // Save metadata to scans.json
    QList<Scan> allScans = loadAllScans();
    
    // Update or append
    bool found = false;
    for (int i = 0; i < allScans.size(); ++i) {
        if (allScans[i].id == scan.id) {
            allScans[i] = scan;
            found = true;
            qDebug() << "[ScanStorage] Updated existing scan in metadata";
            break;
        }
    }
    
    if (!found) {
        allScans.prepend(scan); // Add to beginning
        qDebug() << "[ScanStorage] Added new scan to metadata";
    }
    
    // Write scans.json
    QJsonArray scansArray;
    for (const Scan& s : allScans) {
        scansArray.append(s.toJson());
    }
    
    QJsonDocument doc(scansArray);
    QFile file(baseDirectory + "/scans.json");
    
    if (!file.open(QIODevice::WriteOnly)) {
        qCritical() << "[ScanStorage] Failed to open scans.json for writing";
        return false;
    }
    
    qint64 written = file.write(doc.toJson(QJsonDocument::Indented));
    file.close();
    
    if (written > 0) {
        qDebug() << "[ScanStorage] ✓ Scan saved successfully (" << written << "bytes written)";
        
        // Also save to database
        QString stitchedPath = getScanDirectory(scan.id) + "/stitched.jpg";
        QString analyzedPath = getScanDirectory(scan.id) + "/analyzed.jpg";
        QString thumbPath = getScanDirectory(scan.id) + "/thumbnail.jpg";
        QStringList sourcePaths;
        for (const QString& id : scan.sourceImageIDs) {
            sourcePaths.append(getScanDirectory(scan.id) + "/source_" + id + ".jpg");
        }
        
        DatabaseManager::instance()->saveScan(
            scan,
            stitchedPath,
            analyzedPath,
            thumbPath,
            sourcePaths
        );
        qDebug() << "[ScanStorage] ✓ Scan saved to database";
        
        return true;
    } else {
        qCritical() << "[ScanStorage] Failed to write scans.json";
        return false;
    }
}

QList<Scan> ScanStorageManager::loadAllScans() {
    QList<Scan> scans;
    
    QFile file(baseDirectory + "/scans.json");
    if (!file.exists()) {
        qDebug() << "[ScanStorage] scans.json does not exist yet (first run)";
        return scans;
    }
    
    if (!file.open(QIODevice::ReadOnly)) {
        qCritical() << "[ScanStorage] Failed to open scans.json for reading";
        return scans;
    }
    
    QByteArray data = file.readAll();
    file.close();
    
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isArray()) {
        qCritical() << "[ScanStorage] scans.json is not a valid array";
        return scans;
    }
    
    QJsonArray array = doc.array();
    qDebug() << "[ScanStorage] Loading" << array.size() << "scans from storage";
    
    for (const QJsonValue& value : array) {
        if (value.isObject()) {
            scans.append(Scan::fromJson(value.toObject()));
        }
    }
    
    qDebug() << "[ScanStorage] ✓ Loaded" << scans.size() << "scans from JSON";
    
    // Also try loading from database (preferred source)
    QList<Scan> dbScans = DatabaseManager::instance()->loadAllScans();
    if (!dbScans.isEmpty()) {
        qDebug() << "[ScanStorage] ✓ Loaded" << dbScans.size() << "scans from database (using this)";
        return dbScans;
    }
    
    return scans;
}

Scan ScanStorageManager::loadScan(const QString& scanId) {
    QList<Scan> allScans = loadAllScans();
    
    for (const Scan& scan : allScans) {
        if (scan.id == scanId) {
            qDebug() << "[ScanStorage] Found scan:" << scanId;
            return scan;
        }
    }
    
    qWarning() << "[ScanStorage] Scan not found:" << scanId;
    return Scan(); // Return empty scan
}

bool ScanStorageManager::updateScan(const Scan& scan) {
    qDebug() << "[ScanStorage] Updating scan:" << scan.id;
    
    // Load all scans
    QList<Scan> allScans = loadAllScans();
    
    // Find and update
    bool found = false;
    for (int i = 0; i < allScans.size(); ++i) {
        if (allScans[i].id == scan.id) {
            allScans[i] = scan;
            found = true;
            break;
        }
    }
    
    if (!found) {
        qWarning() << "[ScanStorage] Scan not found for update:" << scan.id;
        return false;
    }
    
    // Write back
    QJsonArray scansArray;
    for (const Scan& s : allScans) {
        scansArray.append(s.toJson());
    }
    
    QJsonDocument doc(scansArray);
    QFile file(baseDirectory + "/scans.json");
    
    if (!file.open(QIODevice::WriteOnly)) {
        qCritical() << "[ScanStorage] Failed to open scans.json for writing";
        return false;
    }
    
    file.write(doc.toJson(QJsonDocument::Indented));
    file.close();
    
    qDebug() << "[ScanStorage] ✓ Scan updated successfully";
    return true;
}

bool ScanStorageManager::deleteScan(const QString& scanId) {
    qDebug() << "[ScanStorage] Deleting scan:" << scanId;
    
    // Delete directory
    QString scanDir = getScanDirectory(scanId);
    QDir dir(scanDir);
    
    if (dir.exists()) {
        if (dir.removeRecursively()) {
            qDebug() << "[ScanStorage] ✓ Deleted scan directory:" << scanDir;
        } else {
            qWarning() << "[ScanStorage] Failed to delete scan directory:" << scanDir;
        }
    }
    
    // Remove from scans.json
    QList<Scan> allScans = loadAllScans();
    
    for (int i = 0; i < allScans.size(); ++i) {
        if (allScans[i].id == scanId) {
            allScans.removeAt(i);
            qDebug() << "[ScanStorage] Removed scan from metadata";
            break;
        }
    }
    
    // Write back
    QJsonArray scansArray;
    for (const Scan& s : allScans) {
        scansArray.append(s.toJson());
    }
    
    QJsonDocument doc(scansArray);
    QFile file(baseDirectory + "/scans.json");
    
    if (!file.open(QIODevice::WriteOnly)) {
        qCritical() << "[ScanStorage] Failed to open scans.json for writing";
        return false;
    }
    
    file.write(doc.toJson(QJsonDocument::Indented));
    file.close();
    
    qDebug() << "[ScanStorage] ✓ Scan deleted successfully";
    return true;
}

