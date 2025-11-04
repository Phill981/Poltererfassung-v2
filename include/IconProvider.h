#ifndef ICONPROVIDER_H
#define ICONPROVIDER_H

#include <QIcon>
#include <QPainter>
#include <QPixmap>
#include <QString>

class IconProvider {
public:
    static QIcon getDashboardIcon(const QColor& color = Qt::white);
    static QIcon getScanIcon(const QColor& color = Qt::white);
    static QIcon getHistoryIcon(const QColor& color = Qt::white);
    static QIcon getSettingsIcon(const QColor& color = Qt::white);
    
    static QPixmap getDashboardIconPixmap(const QColor& color = Qt::white);
    static QPixmap getScanIconPixmap(const QColor& color = Qt::white);
    static QPixmap getHistoryIconPixmap(const QColor& color = Qt::white);
    static QPixmap getSettingsIconPixmap(const QColor& color = Qt::white);
    
    static QPixmap getSunIcon(int size, const QColor& color);
    static QPixmap getCalendarIcon(int size, const QColor& color);
    
    static QPixmap getChartIconCard(int size);
    static QPixmap getTreeIconCard(int size);
    static QPixmap getCubeIconCard(int size);
    static QPixmap getChipIconCard(int size);
    
    // Button icons
    static QPixmap getEditIcon(int size = 20);
    static QPixmap getDeleteIcon(int size = 20);
    static QPixmap getExportIcon(int size = 20);
    static QPixmap getCameraIcon(int size = 20);
    static QPixmap getFileIcon(int size = 20);
    static QPixmap getBackIcon(int size = 20);
    static QPixmap getForwardIcon(int size = 20);
    static QPixmap getAnalyzeIcon(int size = 20);
    
private:
    static void drawDashboardIcon(QPainter& painter, const QRect& rect, const QColor& color);
    static void drawCameraIcon(QPainter& painter, const QRect& rect, const QColor& color);
    static void drawClockIcon(QPainter& painter, const QRect& rect, const QColor& color);
    static void drawCogIcon(QPainter& painter, const QRect& rect, const QColor& color);
};

#endif // ICONPROVIDER_H