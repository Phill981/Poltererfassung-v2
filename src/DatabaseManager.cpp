#include "DatabaseManager.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QStandardPaths>
#include <QDir>
#include <QVariant>
#include <QDebug>
#include <QJsonDocument>
#include <QJsonArray>

DatabaseManager* DatabaseManager::m_instance = nullptr;

DatabaseManager::DatabaseManager() {
    // Set database path in app data directory
    QString dataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataPath);
    dbPath = dataPath + "/scans.db";
    
    qDebug() << "[DatabaseManager] Database path:" << dbPath;
}

DatabaseManager::~DatabaseManager() {
    if (db.isOpen()) {
        db.close();
    }
}

DatabaseManager* DatabaseManager::instance() {
    if (!m_instance) {
        m_instance = new DatabaseManager();
    }
    return m_instance;
}

bool DatabaseManager::initialize() {
    // Setup SQLite database
    db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName(dbPath);
    
    if (!db.open()) {
        qCritical() << "[DatabaseManager] Failed to open database:" << db.lastError().text();
        return false;
    }
    
    qDebug() << "[DatabaseManager] Database opened successfully";
    
    // Create tables if they don't exist
    return createTables();
}

bool DatabaseManager::createTables() {
    QSqlQuery query(db);
    
    // Scans table
    QString createScansTable = R"(
        CREATE TABLE IF NOT EXISTS scans (
            id TEXT PRIMARY KEY,
            scanName TEXT NOT NULL,
            location TEXT,
            createdAt TEXT NOT NULL,
            updatedAt TEXT,
            latitude REAL DEFAULT -999,
            longitude REAL DEFAULT -999,
            stitchedImagePath TEXT,
            analyzedImagePath TEXT,
            thumbnailPath TEXT,
            sourceImagePaths TEXT,
            detectedStems INTEGER DEFAULT 0,
            detectedArea REAL DEFAULT 0.0,
            estimatedVolume REAL DEFAULT 0.0,
            aiConfidence REAL DEFAULT -1.0,
            correctedStems INTEGER DEFAULT -1,
            correctedArea REAL DEFAULT -1.0,
            correctedVolume REAL DEFAULT -1.0,
            imageRotation REAL DEFAULT 0.0
        )
    )";
    
    if (!query.exec(createScansTable)) {
        qCritical() << "[DatabaseManager] Failed to create scans table:" << query.lastError().text();
        return false;
    }
    
    qDebug() << "[DatabaseManager] Tables created/verified successfully";
    
    // Create indices for better query performance
    query.exec("CREATE INDEX IF NOT EXISTS idx_createdAt ON scans(createdAt DESC)");
    query.exec("CREATE INDEX IF NOT EXISTS idx_location ON scans(location)");
    
    return true;
}

bool DatabaseManager::saveScan(const Scan& scan, const QString& stitchedImagePath, 
                                const QString& analyzedImagePath, const QString& thumbnailPath,
                                const QStringList& sourceImagePaths) {
    QSqlQuery query(db);
    
    // Convert sourceImagePaths to JSON string
    QJsonArray pathsArray;
    for (const QString& path : sourceImagePaths) {
        pathsArray.append(path);
    }
    QString pathsJson = QString::fromUtf8(QJsonDocument(pathsArray).toJson(QJsonDocument::Compact));
    
    query.prepare(R"(
        INSERT INTO scans (
            id, scanName, location, createdAt, updatedAt,
            latitude, longitude,
            stitchedImagePath, analyzedImagePath, thumbnailPath, sourceImagePaths,
            detectedStems, detectedArea, estimatedVolume, aiConfidence,
            correctedStems, correctedArea, correctedVolume, imageRotation
        ) VALUES (
            :id, :scanName, :location, :createdAt, :updatedAt,
            :latitude, :longitude,
            :stitchedImagePath, :analyzedImagePath, :thumbnailPath, :sourceImagePaths,
            :detectedStems, :detectedArea, :estimatedVolume, :aiConfidence,
            :correctedStems, :correctedArea, :correctedVolume, :imageRotation
        )
    )");
    
    query.bindValue(":id", scan.id);
    query.bindValue(":scanName", scan.scanName);
    query.bindValue(":location", QString());  // Will be set by user
    query.bindValue(":createdAt", scan.createdAt.toString(Qt::ISODate));
    query.bindValue(":updatedAt", scan.updatedAt.isValid() ? scan.updatedAt.toString(Qt::ISODate) : QVariant());
    query.bindValue(":latitude", scan.latitude);
    query.bindValue(":longitude", scan.longitude);
    query.bindValue(":stitchedImagePath", stitchedImagePath);
    query.bindValue(":analyzedImagePath", analyzedImagePath);
    query.bindValue(":thumbnailPath", thumbnailPath);
    query.bindValue(":sourceImagePaths", pathsJson);
    query.bindValue(":detectedStems", scan.analysis.detectedStems);
    query.bindValue(":detectedArea", scan.analysis.detectedArea);
    query.bindValue(":estimatedVolume", scan.analysis.estimatedVolume);
    query.bindValue(":aiConfidence", scan.analysis.aiConfidence);
    query.bindValue(":correctedStems", scan.analysis.correctedStems);
    query.bindValue(":correctedArea", scan.analysis.correctedArea);
    query.bindValue(":correctedVolume", scan.analysis.correctedVolume);
    query.bindValue(":imageRotation", scan.imageRotation);
    
    if (!query.exec()) {
        qCritical() << "[DatabaseManager] Failed to save scan:" << query.lastError().text();
        return false;
    }
    
    qDebug() << "[DatabaseManager] Scan saved:" << scan.id;
    return true;
}

bool DatabaseManager::updateScan(const Scan& scan) {
    QSqlQuery query(db);
    
    query.prepare(R"(
        UPDATE scans SET
            scanName = :scanName,
            location = :location,
            updatedAt = :updatedAt,
            latitude = :latitude,
            longitude = :longitude,
            correctedStems = :correctedStems,
            correctedArea = :correctedArea,
            correctedVolume = :correctedVolume,
            imageRotation = :imageRotation
        WHERE id = :id
    )");
    
    query.bindValue(":id", scan.id);
    query.bindValue(":scanName", scan.scanName);
    query.bindValue(":location", QString());  // User-provided location
    query.bindValue(":updatedAt", QDateTime::currentDateTime().toString(Qt::ISODate));
    query.bindValue(":latitude", scan.latitude);
    query.bindValue(":longitude", scan.longitude);
    query.bindValue(":correctedStems", scan.analysis.correctedStems);
    query.bindValue(":correctedArea", scan.analysis.correctedArea);
    query.bindValue(":correctedVolume", scan.analysis.correctedVolume);
    query.bindValue(":imageRotation", scan.imageRotation);
    
    if (!query.exec()) {
        qCritical() << "[DatabaseManager] Failed to update scan:" << query.lastError().text();
        return false;
    }
    
    qDebug() << "[DatabaseManager] Scan updated:" << scan.id;
    return true;
}

bool DatabaseManager::deleteScan(const QString& scanId) {
    QSqlQuery query(db);
    query.prepare("DELETE FROM scans WHERE id = :id");
    query.bindValue(":id", scanId);
    
    if (!query.exec()) {
        qCritical() << "[DatabaseManager] Failed to delete scan:" << query.lastError().text();
        return false;
    }
    
    qDebug() << "[DatabaseManager] Scan deleted:" << scanId;
    return true;
}

Scan DatabaseManager::loadScan(const QString& scanId) {
    QSqlQuery query(db);
    query.prepare("SELECT * FROM scans WHERE id = :id");
    query.bindValue(":id", scanId);
    
    if (!query.exec() || !query.next()) {
        qWarning() << "[DatabaseManager] Failed to load scan:" << scanId;
        return Scan();
    }
    
    ScanRecord record = scanRecordFromQuery(query);
    return scanFromRecord(record);
}

QList<Scan> DatabaseManager::loadAllScans() {
    QSqlQuery query(db);
    query.prepare("SELECT * FROM scans ORDER BY createdAt DESC");
    
    QList<Scan> scans;
    if (!query.exec()) {
        qCritical() << "[DatabaseManager] Failed to load scans:" << query.lastError().text();
        return scans;
    }
    
    while (query.next()) {
        ScanRecord record = scanRecordFromQuery(query);
        scans.append(scanFromRecord(record));
    }
    
    qDebug() << "[DatabaseManager] Loaded" << scans.size() << "scans";
    return scans;
}

QList<Scan> DatabaseManager::loadScansFiltered(const QString& searchText, const QString& filter, 
                                                int limit, int offset) {
    QSqlQuery query(db);
    QString sql = "SELECT * FROM scans WHERE 1=1";
    
    // Apply search filter
    if (!searchText.isEmpty()) {
        sql += " AND (scanName LIKE :search OR location LIKE :search OR id LIKE :search)";
    }
    
    // Apply date filter
    QDateTime now = QDateTime::currentDateTime();
    if (filter == "Heute") {
        sql += " AND date(createdAt) = date(:filterDate)";
    } else if (filter == "Diese Woche") {
        sql += " AND createdAt >= :filterDate";
    } else if (filter == "Diesen Monat") {
        sql += " AND createdAt >= :filterDate";
    }
    
    sql += " ORDER BY createdAt DESC";
    
    // Apply pagination
    if (limit > 0) {
        sql += " LIMIT :limit OFFSET :offset";
    }
    
    query.prepare(sql);
    
    if (!searchText.isEmpty()) {
        query.bindValue(":search", "%" + searchText + "%");
    }
    
    if (filter == "Heute") {
        query.bindValue(":filterDate", now.toString("yyyy-MM-dd"));
    } else if (filter == "Diese Woche") {
        query.bindValue(":filterDate", now.addDays(-7).toString(Qt::ISODate));
    } else if (filter == "Diesen Monat") {
        query.bindValue(":filterDate", now.addMonths(-1).toString(Qt::ISODate));
    }
    
    if (limit > 0) {
        query.bindValue(":limit", limit);
        query.bindValue(":offset", offset);
    }
    
    QList<Scan> scans;
    if (!query.exec()) {
        qCritical() << "[DatabaseManager] Failed to load filtered scans:" << query.lastError().text();
        return scans;
    }
    
    while (query.next()) {
        ScanRecord record = scanRecordFromQuery(query);
        scans.append(scanFromRecord(record));
    }
    
    return scans;
}

int DatabaseManager::getTotalScansCount() {
    QSqlQuery query(db);
    query.exec("SELECT COUNT(*) FROM scans");
    
    if (query.next()) {
        return query.value(0).toInt();
    }
    return 0;
}

DashboardStats DatabaseManager::getDashboardStats() {
    DashboardStats stats;
    QDateTime now = QDateTime::currentDateTime();
    
    // Scans today
    stats.scansToday = getScansCount(now.date().startOfDay(), now);
    
    // Scans this week
    stats.scansThisWeek = getScansCount(now.addDays(-7), now);
    
    // Scans this month
    stats.scansThisMonth = getScansCount(now.addMonths(-1), now);
    
    // Total scans
    stats.totalScans = getTotalScansCount();
    
    // Total logs and volume
    QSqlQuery query(db);
    query.exec(R"(
        SELECT 
            SUM(CASE WHEN correctedStems >= 0 THEN correctedStems ELSE detectedStems END),
            SUM(CASE WHEN correctedVolume >= 0 THEN correctedVolume ELSE estimatedVolume END),
            AVG(CASE WHEN aiConfidence >= 0 THEN aiConfidence ELSE NULL END)
        FROM scans
    )");
    
    if (query.next()) {
        stats.totalLogs = query.value(0).toInt();
        stats.totalVolume = query.value(1).toDouble();
        stats.avgAccuracy = query.value(2).toDouble();
    }
    
    // Recent scans
    stats.recentScans = getRecentScans(10);
    
    return stats;
}

int DatabaseManager::getScansCount(const QDateTime& startDate, const QDateTime& endDate) {
    QSqlQuery query(db);
    query.prepare("SELECT COUNT(*) FROM scans WHERE createdAt >= :start AND createdAt <= :end");
    query.bindValue(":start", startDate.toString(Qt::ISODate));
    query.bindValue(":end", endDate.toString(Qt::ISODate));
    
    if (query.exec() && query.next()) {
        return query.value(0).toInt();
    }
    return 0;
}

QList<ScanRecord> DatabaseManager::getRecentScans(int limit) {
    QSqlQuery query(db);
    query.prepare("SELECT * FROM scans ORDER BY createdAt DESC LIMIT :limit");
    query.bindValue(":limit", limit);
    
    QList<ScanRecord> records;
    if (!query.exec()) {
        return records;
    }
    
    while (query.next()) {
        records.append(scanRecordFromQuery(query));
    }
    
    return records;
}

bool DatabaseManager::databaseExists() {
    return QFile::exists(dbPath);
}

QString DatabaseManager::getDatabasePath() {
    return dbPath;
}

ScanRecord DatabaseManager::scanRecordFromQuery(QSqlQuery& query) {
    ScanRecord record;
    
    record.id = query.value("id").toString();
    record.scanName = query.value("scanName").toString();
    record.location = query.value("location").toString();
    record.createdAt = QDateTime::fromString(query.value("createdAt").toString(), Qt::ISODate);
    record.updatedAt = QDateTime::fromString(query.value("updatedAt").toString(), Qt::ISODate);
    record.latitude = query.value("latitude").toDouble();
    record.longitude = query.value("longitude").toDouble();
    record.stitchedImagePath = query.value("stitchedImagePath").toString();
    record.analyzedImagePath = query.value("analyzedImagePath").toString();
    record.thumbnailPath = query.value("thumbnailPath").toString();
    
    // Parse source image paths from JSON
    QString pathsJson = query.value("sourceImagePaths").toString();
    QJsonArray pathsArray = QJsonDocument::fromJson(pathsJson.toUtf8()).array();
    for (const QJsonValue& value : pathsArray) {
        record.sourceImagePaths.append(value.toString());
    }
    
    record.detectedStems = query.value("detectedStems").toInt();
    record.detectedArea = query.value("detectedArea").toDouble();
    record.estimatedVolume = query.value("estimatedVolume").toDouble();
    record.aiConfidence = query.value("aiConfidence").toDouble();
    record.correctedStems = query.value("correctedStems").toInt();
    record.correctedArea = query.value("correctedArea").toDouble();
    record.correctedVolume = query.value("correctedVolume").toDouble();
    record.imageRotation = query.value("imageRotation").toDouble();
    
    return record;
}

Scan DatabaseManager::scanFromRecord(const ScanRecord& record) {
    Scan scan;
    
    scan.id = record.id;
    scan.scanName = record.scanName;
    scan.createdAt = record.createdAt;
    scan.updatedAt = record.updatedAt;
    scan.latitude = record.latitude;
    scan.longitude = record.longitude;
    scan.imageRotation = record.imageRotation;
    
    // Analysis results
    scan.analysis.detectedStems = record.detectedStems;
    scan.analysis.detectedArea = record.detectedArea;
    scan.analysis.estimatedVolume = record.estimatedVolume;
    scan.analysis.aiConfidence = record.aiConfidence;
    scan.analysis.correctedStems = record.correctedStems;
    scan.analysis.correctedArea = record.correctedArea;
    scan.analysis.correctedVolume = record.correctedVolume;
    scan.analysis.analysisDate = record.createdAt;
    scan.analysis.lastEditedAt = record.updatedAt;
    
    return scan;
}

bool DatabaseManager::executeQuery(const QString& query) {
    QSqlQuery q(db);
    if (!q.exec(query)) {
        qCritical() << "[DatabaseManager] Query failed:" << q.lastError().text();
        return false;
    }
    return true;
}

