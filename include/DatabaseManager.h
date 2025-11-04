#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QSqlDatabase>
#include <QString>
#include <QDateTime>
#include <QList>
#include "ScanDataStructure.h"

// Database Record für Scans (simplified version of Scan for DB queries)
struct ScanRecord {
    QString id;
    QString scanName;
    QString location;            // NEW: Location where scan was made
    QDateTime createdAt;
    QDateTime updatedAt;
    
    // GPS
    double latitude;
    double longitude;
    
    // Image paths
    QString stitchedImagePath;
    QString analyzedImagePath;
    QString thumbnailPath;
    QStringList sourceImagePaths;
    
    // Analysis results
    int detectedStems;
    double detectedArea;
    double estimatedVolume;
    double aiConfidence;
    int correctedStems;
    double correctedArea;
    double correctedVolume;
    double imageRotation;
};

// Statistics für Dashboard
struct DashboardStats {
    int scansToday;
    int scansThisWeek;
    int scansThisMonth;
    int totalScans;
    int totalLogs;
    double totalVolume;
    double avgAccuracy;
    QList<ScanRecord> recentScans;
};

class DatabaseManager {
public:
    static DatabaseManager* instance();
    
    // Initialize database (create tables if not exist)
    bool initialize();
    
    // Scan operations
    bool saveScan(const Scan& scan, const QString& stitchedImagePath, 
                  const QString& analyzedImagePath, const QString& thumbnailPath,
                  const QStringList& sourceImagePaths);
    bool updateScan(const Scan& scan);
    bool deleteScan(const QString& scanId);
    
    Scan loadScan(const QString& scanId);
    QList<Scan> loadAllScans();
    QList<Scan> loadScansFiltered(const QString& searchText, const QString& filter, 
                                   int limit = -1, int offset = 0);
    int getTotalScansCount();
    
    // Dashboard statistics
    DashboardStats getDashboardStats();
    int getScansCount(const QDateTime& startDate, const QDateTime& endDate);
    QList<ScanRecord> getRecentScans(int limit = 10);
    
    // Utility
    bool databaseExists();
    QString getDatabasePath();
    
private:
    DatabaseManager();
    ~DatabaseManager();
    
    bool createTables();
    bool executeQuery(const QString& query);
    ScanRecord scanRecordFromQuery(class QSqlQuery& query);
    Scan scanFromRecord(const ScanRecord& record);
    
    static DatabaseManager* m_instance;
    QSqlDatabase db;
    QString dbPath;
};

#endif // DATABASEMANAGER_H

