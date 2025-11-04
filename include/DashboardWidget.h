#ifndef DASHBOARDWIDGET_H
#define DASHBOARDWIDGET_H

#include <QWidget>

class QLabel;
class QListWidget;

class DashboardWidget : public QWidget {
    Q_OBJECT

public:
    explicit DashboardWidget(QWidget *parent = nullptr);
    void updateStats(int scansToday, const QString& scansTodaySubtitle, int scansThisWeek, const QString& scansThisWeekSubtitle, int totalScans, int totalLogs, double totalVolume, double avgAccuracy);
    void refreshStats(); // Load stats from database

private:
    void setupUI();
    QWidget* createSummaryCard(const QString& title, const QPixmap& icon);
    QWidget* createStatCard(const QString& title, const QPixmap& icon);

    QLabel* scansTodayValueLabel;
    QLabel* scansTodaySubtitleLabel;
    QLabel* scansThisWeekValueLabel;
    QLabel* scansThisWeekSubtitleLabel;
    QLabel* totalScansValueLabel;
    QLabel* totalLogsValueLabel;
    QLabel* totalVolumeValueLabel;
    QLabel* avgAccuracyValueLabel;

    QListWidget* recentScansList;
};

#endif // DASHBOARDWIDGET_H