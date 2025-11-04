#include "IconProvider.h"
#include <QPainter>

// Button icons implementation
QPixmap IconProvider::getEditIcon(int size) {
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    
    QPen pen(QColor(177, 200, 10), 2);
    painter.setPen(pen);
    
    // Draw pencil
    painter.drawLine(size * 0.3, size * 0.7, size * 0.7, size * 0.3);
    painter.drawLine(size * 0.7, size * 0.3, size * 0.8, size * 0.2);
    painter.drawLine(size * 0.2, size * 0.8, size * 0.3, size * 0.7);
    
    return pixmap;
}

QPixmap IconProvider::getDeleteIcon(int size) {
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    
    QPen pen(QColor(244, 67, 54), 2);
    painter.setPen(pen);
    
    // Draw trash can
    painter.drawRect(size * 0.25, size * 0.35, size * 0.5, size * 0.5);
    painter.drawLine(size * 0.2, size * 0.3, size * 0.8, size * 0.3);
    painter.drawLine(size * 0.4, size * 0.2, size * 0.6, size * 0.2);
    
    return pixmap;
}

QPixmap IconProvider::getExportIcon(int size) {
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    
    QPen pen(QColor(177, 200, 10), 2);
    painter.setPen(pen);
    
    // Draw document
    painter.drawRect(size * 0.25, size * 0.2, size * 0.5, size * 0.6);
    painter.drawLine(size * 0.35, size * 0.4, size * 0.65, size * 0.4);
    painter.drawLine(size * 0.35, size * 0.55, size * 0.65, size * 0.55);
    
    return pixmap;
}

QPixmap IconProvider::getCameraIcon(int size) {
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    
    QPen pen(QColor(0, 0, 0), 2);
    painter.setPen(pen);
    
    // Draw camera
    painter.drawRect(size * 0.2, size * 0.3, size * 0.6, size * 0.5);
    painter.drawEllipse(QPointF(size * 0.5, size * 0.55), size * 0.15, size * 0.15);
    painter.drawRect(size * 0.4, size * 0.2, size * 0.2, size * 0.1);
    
    return pixmap;
}

QPixmap IconProvider::getFileIcon(int size) {
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    
    QPen pen(QColor(0, 0, 0), 2);
    painter.setPen(pen);
    
    // Draw folder
    painter.drawRect(size * 0.2, size * 0.4, size * 0.6, size * 0.4);
    painter.drawRect(size * 0.2, size * 0.3, size * 0.3, size * 0.1);
    
    return pixmap;
}

QPixmap IconProvider::getBackIcon(int size) {
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    
    QPen pen(QColor(177, 200, 10), 2);
    painter.setPen(pen);
    
    // Draw arrow pointing left
    painter.drawLine(size * 0.3, size * 0.5, size * 0.7, size * 0.5);
    painter.drawLine(size * 0.3, size * 0.5, size * 0.45, size * 0.35);
    painter.drawLine(size * 0.3, size * 0.5, size * 0.45, size * 0.65);
    
    return pixmap;
}

QPixmap IconProvider::getForwardIcon(int size) {
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    
    QPen pen(QColor(177, 200, 10), 2);
    painter.setPen(pen);
    
    // Draw arrow pointing right
    painter.drawLine(size * 0.3, size * 0.5, size * 0.7, size * 0.5);
    painter.drawLine(size * 0.7, size * 0.5, size * 0.55, size * 0.35);
    painter.drawLine(size * 0.7, size * 0.5, size * 0.55, size * 0.65);
    
    return pixmap;
}

QPixmap IconProvider::getAnalyzeIcon(int size) {
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    
    QPen pen(QColor(0, 0, 0), 2);
    painter.setPen(pen);
    
    // Draw magnifying glass
    painter.drawEllipse(QPointF(size * 0.4, size * 0.4), size * 0.25, size * 0.25);
    painter.drawLine(size * 0.58, size * 0.58, size * 0.75, size * 0.75);
    
    return pixmap;
}

