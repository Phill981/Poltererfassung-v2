#include "DashboardWidget.h"
#include "DatabaseManager.h"
#include <QVBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QListWidget>
#include <QScrollArea>
#include <QDebug>
#include <QTimer>
#include <QDateTime>
#include <QBrush>
#include "IconProvider.h"

DashboardWidget::DashboardWidget(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("dashboardWidget");
    setupUI();
    // Load real stats after UI is fully initialized
    QTimer::singleShot(100, this, &DashboardWidget::refreshStats);
}

void DashboardWidget::setupUI() {
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    QScrollArea* scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setObjectName("dashboardScrollArea");

    QWidget* container = new QWidget();
    QVBoxLayout* contentLayout = new QVBoxLayout(container);
    contentLayout->setContentsMargins(60, 40, 60, 40);
    contentLayout->setSpacing(25);

    QGridLayout* summaryGrid = new QGridLayout();
    summaryGrid->setSpacing(20);
    
    QWidget* todayCard = createSummaryCard("Heutige Aktivität", IconProvider::getSunIcon(24, QColor(245, 183, 0)));
    scansTodayValueLabel = todayCard->findChild<QLabel*>("valueLabel");
    scansTodaySubtitleLabel = todayCard->findChild<QLabel*>("subtitleLabel");
    
    QWidget* weekCard = createSummaryCard("Letzte 7 Tage", IconProvider::getCalendarIcon(24, QColor(255,255,255)));
    scansThisWeekValueLabel = weekCard->findChild<QLabel*>("valueLabel");
    scansThisWeekSubtitleLabel = weekCard->findChild<QLabel*>("subtitleLabel");
    
    summaryGrid->addWidget(todayCard, 0, 0);
    summaryGrid->addWidget(weekCard, 0, 1);
    contentLayout->addLayout(summaryGrid);

    QGridLayout* statsGrid = new QGridLayout();
    statsGrid->setSpacing(20);
    
    QWidget* totalScansCard = createStatCard("Gesamt-Scans", IconProvider::getChartIconCard(48));
    totalScansValueLabel = totalScansCard->findChild<QLabel*>("valueLabel");

    QWidget* totalLogsCard = createStatCard("Stämme", IconProvider::getTreeIconCard(48));
    totalLogsValueLabel = totalLogsCard->findChild<QLabel*>("valueLabel");

    QWidget* totalVolumeCard = createStatCard("Volumen", IconProvider::getCubeIconCard(48));
    totalVolumeValueLabel = totalVolumeCard->findChild<QLabel*>("valueLabel");

    QWidget* avgAccuracyCard = createStatCard("Ø KI-Genauigkeit", IconProvider::getChipIconCard(48));
    avgAccuracyValueLabel = avgAccuracyCard->findChild<QLabel*>("valueLabel");
    
    statsGrid->addWidget(totalScansCard, 0, 0);
    statsGrid->addWidget(totalLogsCard, 0, 1);
    statsGrid->addWidget(totalVolumeCard, 0, 2);
    statsGrid->addWidget(avgAccuracyCard, 0, 3);
    contentLayout->addLayout(statsGrid);
    
    QLabel* recentTitle = new QLabel("Letzte Scans", this);
    recentTitle->setObjectName("sectionHeader");
    contentLayout->addWidget(recentTitle);
    
    recentScansList = new QListWidget(this);
    recentScansList->setObjectName("recentScansList");
    contentLayout->addWidget(recentScansList);

    contentLayout->addStretch(1);
    
    scrollArea->setWidget(container);
    mainLayout->addWidget(scrollArea);
}

QWidget* DashboardWidget::createSummaryCard(const QString& title, const QPixmap& icon) {
    QFrame* card = new QFrame(this);
    card->setObjectName("summaryCard");
    
    QVBoxLayout* layout = new QVBoxLayout(card);
    layout->setSpacing(4);
    
    QHBoxLayout* headerLayout = new QHBoxLayout();
    headerLayout->setSpacing(12);
    QLabel* iconLabel = new QLabel(card);
    iconLabel->setPixmap(icon);
    iconLabel->setFixedSize(24,24);
    iconLabel->setStyleSheet("background: transparent;");
    QLabel* titleLabel = new QLabel(title, card);
    titleLabel->setObjectName("cardTitle");
    titleLabel->setStyleSheet("background: transparent;");
    headerLayout->addWidget(iconLabel);
    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch();
    
    QLabel* valueLabel = new QLabel("0", card);
    valueLabel->setObjectName("valueLabel");
    valueLabel->setStyleSheet("background: transparent;");
    
    QLabel* subtitleLabel = new QLabel("", card);
    subtitleLabel->setObjectName("cardSubtitle");
    subtitleLabel->setStyleSheet("background: transparent;");
    
    layout->addLayout(headerLayout);
    layout->addSpacing(12);
    layout->addWidget(valueLabel);
    layout->addWidget(subtitleLabel);
    layout->addStretch();
    
    return card;
}

QWidget* DashboardWidget::createStatCard(const QString& title, const QPixmap& icon) {
    QFrame* card = new QFrame(this);
    card->setObjectName("statCard");

    QVBoxLayout* layout = new QVBoxLayout(card);
    layout->setSpacing(12);
    layout->setAlignment(Qt::AlignLeft);

    QLabel* iconLabel = new QLabel(card);
    iconLabel->setPixmap(icon);
    iconLabel->setFixedSize(48, 48);
    iconLabel->setStyleSheet("background: transparent;");

    QLabel* valueLabel = new QLabel("0", card);
    valueLabel->setObjectName("valueLabel");
    valueLabel->setStyleSheet("background: transparent;");
    
    QLabel* titleLabel = new QLabel(title, card);
    titleLabel->setObjectName("statTitle");
    titleLabel->setStyleSheet("background: transparent;");

    layout->addWidget(iconLabel);
    layout->addWidget(valueLabel);
    layout->addWidget(titleLabel);
    layout->addStretch();
    
    return card;
}

void DashboardWidget::updateStats(int scansToday, const QString& scansTodaySubtitle, int scansThisWeek, const QString& scansThisWeekSubtitle, int totalScans, int totalLogs, double totalVolume, double avgAccuracy) {
    qDebug() << "[Dashboard] Updating stats:"
             << "Today:" << scansToday
             << "Week:" << scansThisWeek
             << "Total:" << totalScans
             << "Logs:" << totalLogs
             << "Volume:" << totalVolume
             << "Accuracy:" << avgAccuracy;
    
    if(scansTodayValueLabel) scansTodayValueLabel->setText(QString::number(scansToday));
    if(scansTodaySubtitleLabel) scansTodaySubtitleLabel->setText(scansTodaySubtitle);
    if(scansThisWeekValueLabel) scansThisWeekValueLabel->setText(QString::number(scansThisWeek));
    if(scansThisWeekSubtitleLabel) scansThisWeekSubtitleLabel->setText(scansThisWeekSubtitle);
    if(totalScansValueLabel) totalScansValueLabel->setText(QString::number(totalScans));
    if(totalLogsValueLabel) totalLogsValueLabel->setText(QString::number(totalLogs));
    if(totalVolumeValueLabel) totalVolumeValueLabel->setText(QString::number(totalVolume, 'f', 1) + " m³");
    if(avgAccuracyValueLabel) {
        if (avgAccuracy > 0) {
            avgAccuracyValueLabel->setText(QString::number(avgAccuracy * 100, 'f', 0) + "%");
        } else {
            avgAccuracyValueLabel->setText("N/A");
        }
    }
}

void DashboardWidget::refreshStats() {
    qDebug() << "[Dashboard] Refreshing stats from database...";
    
    if (!DatabaseManager::instance()) {
        qWarning() << "[Dashboard] DatabaseManager not initialized!";
        return;
    }
    
    DashboardStats stats = DatabaseManager::instance()->getDashboardStats();
    
    qDebug() << "[Dashboard] Stats from DB:"
             << "Today:" << stats.scansToday
             << "Week:" << stats.scansThisWeek
             << "Total:" << stats.totalScans
             << "Logs:" << stats.totalLogs
             << "Volume:" << stats.totalVolume
             << "Accuracy:" << stats.avgAccuracy
             << "Recent scans:" << stats.recentScans.size();
    
    // Update stats immediately
    updateStats(
        stats.scansToday,
        QString("%1 Scan%2").arg(stats.scansToday).arg(stats.scansToday == 1 ? "" : "s"),
        stats.scansThisWeek,
        QString("%1 Scan%2 diese Woche").arg(stats.scansThisWeek).arg(stats.scansThisWeek == 1 ? "" : "s"),
        stats.totalScans,
        stats.totalLogs,
        stats.totalVolume,
        stats.avgAccuracy
    );
    
    // Force update of the UI
    if (totalScansValueLabel) totalScansValueLabel->update();
    if (totalLogsValueLabel) totalLogsValueLabel->update();
    if (totalVolumeValueLabel) totalVolumeValueLabel->update();
    if (avgAccuracyValueLabel) avgAccuracyValueLabel->update();
    
    // Update recent scans list
    recentScansList->clear();
    if (stats.recentScans.isEmpty()) {
        QListWidgetItem* emptyItem = new QListWidgetItem("Noch keine Scans vorhanden");
        emptyItem->setForeground(QBrush(QColor("#666666")));
        recentScansList->addItem(emptyItem);
        recentScansList->setMaximumHeight(60);
    } else {
        for (const ScanRecord& record : stats.recentScans) {
            // createdAt is already a QDateTime
            QDateTime createdTime = record.createdAt;
            if (!createdTime.isValid()) {
                createdTime = QDateTime::currentDateTime(); // Fallback
            }
            
            QString itemText = QString("🪵 %1 - %2 Stämme (%3)")
                .arg(record.scanName)
                .arg(record.correctedStems >= 0 ? record.correctedStems : record.detectedStems)
                .arg(createdTime.toString("dd.MM.yyyy HH:mm"));
            
            QListWidgetItem* item = new QListWidgetItem(itemText);
            item->setData(Qt::UserRole, record.id); // Store ID for potential click handling
            item->setForeground(QBrush(QColor("#FFFFFF")));
            recentScansList->addItem(item);
        }
        recentScansList->setMaximumHeight(300);
    }
}