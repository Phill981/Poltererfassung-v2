#include "IconProvider.h"
#include <QPainter>
#include <QPainterPath>

QIcon IconProvider::getDashboardIcon(const QColor& color) {
    QPixmap pixmap(48, 48);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    drawDashboardIcon(painter, pixmap.rect(), color);
    return QIcon(pixmap);
}

QIcon IconProvider::getScanIcon(const QColor& color) {
    QPixmap pixmap(48, 48);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    drawCameraIcon(painter, pixmap.rect(), color);
    return QIcon(pixmap);
}

QIcon IconProvider::getHistoryIcon(const QColor& color) {
    QPixmap pixmap(48, 48);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    drawClockIcon(painter, pixmap.rect(), color);
    return QIcon(pixmap);
}

QIcon IconProvider::getSettingsIcon(const QColor& color) {
    QPixmap pixmap(48, 48);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    drawCogIcon(painter, pixmap.rect(), color);
    return QIcon(pixmap);
}

QPixmap IconProvider::getDashboardIconPixmap(const QColor& color) {
    QPixmap pixmap(48, 48);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    drawDashboardIcon(painter, pixmap.rect(), color);
    return pixmap;
}

QPixmap IconProvider::getScanIconPixmap(const QColor& color) {
    QPixmap pixmap(48, 48);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    drawCameraIcon(painter, pixmap.rect(), color);
    return pixmap;
}

QPixmap IconProvider::getHistoryIconPixmap(const QColor& color) {
    QPixmap pixmap(48, 48);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    drawClockIcon(painter, pixmap.rect(), color);
    return pixmap;
}

QPixmap IconProvider::getSettingsIconPixmap(const QColor& color) {
    QPixmap pixmap(48, 48);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    drawCogIcon(painter, pixmap.rect(), color);
    return pixmap;
}

QPixmap IconProvider::getSunIcon(int size, const QColor& color) {
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(color, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawEllipse(QPointF(size / 2.0, size / 2.0), size / 6.0, size / 6.0);
     for (int i = 0; i < 8; ++i) {
        painter.save();
        painter.translate(size / 2.0, size / 2.0);
        painter.rotate(i * 45);
        painter.drawLine(QPointF(size / 4.0, 0), QPointF(size / 2.8, 0));
        painter.restore();
    }
    return pixmap;
}

QPixmap IconProvider::getCalendarIcon(int size, const QColor& color) {
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    painter.drawRoundedRect(3, 5, size - 6, size - 8, 3, 3);
    return pixmap;
}

QPixmap IconProvider::getTreeIconCard(int size) {
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setBrush(QColor("#8EBF3A"));
    painter.setPen(Qt::NoPen);
    QPainterPath path;
    path.moveTo(size * 0.5, size * 0.95);
    path.arcTo(QRectF(size * 0.25, size * 0.55, size * 0.5, size * 0.4), 0, 180);
    path.closeSubpath();
    path.arcTo(QRectF(size * 0.1, size * 0.2, size * 0.8, size * 0.6), 210, -240);
    path.closeSubpath();
    painter.drawPath(path);
    return pixmap;
}

QPixmap IconProvider::getCubeIconCard(int size) {
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(QColor("#4A90E2"), size/16.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(QColor(74, 144, 226, 80));
    QPainterPath path;
    path.moveTo(size * 0.5, size * 0.1);
    path.lineTo(size * 0.9, size * 0.3);
    path.lineTo(size * 0.9, size * 0.7);
    path.lineTo(size * 0.5, size * 0.9);
    path.lineTo(size * 0.1, size * 0.7);
    path.lineTo(size * 0.1, size * 0.3);
    path.closeSubpath();
    path.moveTo(size * 0.5, size * 0.1);
    path.lineTo(size * 0.5, size * 0.5);
    path.lineTo(size * 0.1, size * 0.7);
    path.moveTo(size * 0.5, size * 0.5);
    path.lineTo(size * 0.9, size * 0.7);
    painter.drawPath(path);
    return pixmap;
}

QPixmap IconProvider::getChartIconCard(int size) {
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setBrush(QColor("#F5B700"));
    painter.setPen(Qt::NoPen);
    float cornerRadius = size / 16.0;
    painter.drawRoundedRect(size * 0.1, size * 0.6, size * 0.2, size * 0.3, cornerRadius, cornerRadius);
    painter.drawRoundedRect(size * 0.4, size * 0.3, size * 0.2, size * 0.6, cornerRadius, cornerRadius);
    painter.drawRoundedRect(size * 0.7, size * 0.5, size * 0.2, size * 0.4, cornerRadius, cornerRadius);
    return pixmap;
}

QPixmap IconProvider::getChipIconCard(int size) {
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    QColor color("#F5A623");
    painter.setPen(QPen(color, size/16.0, Qt::SolidLine, Qt::RoundCap));
    float cornerRadius = size / 12.0;
    painter.drawRoundedRect(size * 0.2, size * 0.2, size * 0.6, size * 0.6, cornerRadius, cornerRadius);
    painter.drawLine(size*0.35, size*0.2, size*0.35, size*0.1);
    painter.drawLine(size*0.65, size*0.2, size*0.65, size*0.1);
    painter.drawLine(size*0.35, size*0.8, size*0.35, size*0.9);
    painter.drawLine(size*0.65, size*0.8, size*0.65, size*0.9);
    painter.drawLine(size*0.2, size*0.35, size*0.1, size*0.35);
    painter.drawLine(size*0.2, size*0.65, size*0.1, size*0.65);
    painter.drawLine(size*0.8, size*0.35, size*0.9, size*0.35);
    painter.drawLine(size*0.8, size*0.65, size*0.9, size*0.65);
    return pixmap;
}

void IconProvider::drawDashboardIcon(QPainter& painter, const QRect& rect, const QColor& color) {
    painter.setPen(QPen(color, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    int s = 8;
    int m = rect.width()/2 - s/2;
    painter.drawRect(m-s-2, rect.center().y()-s-2, s, s);
    painter.drawRect(m+s+2, rect.center().y()-s-2, s, s);
    painter.drawRect(m-s-2, rect.center().y()+2, s, s);
    painter.drawRect(m+s+2, rect.center().y()+2, s, s);
}

void IconProvider::drawCameraIcon(QPainter& painter, const QRect& rect, const QColor& color) {
    painter.setPen(QPen(color, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    int w = 22;
    int h = 16;
    int mX = rect.center().x() - w/2;
    int mY = rect.center().y() - h/2;
    painter.drawRoundedRect(mX, mY, w, h, 4, 4);
    painter.drawEllipse(rect.center(), 6, 6);
}

void IconProvider::drawClockIcon(QPainter& painter, const QRect& rect, const QColor& color) {
    painter.setPen(QPen(color, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(rect.center(), 11, 11);
    painter.drawLine(rect.center(), QPoint(rect.center().x(), rect.center().y() - 6));
    painter.drawLine(rect.center(), QPoint(rect.center().x() + 4, rect.center().y() + 4));
}

void IconProvider::drawCogIcon(QPainter& painter, const QRect& rect, const QColor& color) {
    painter.setPen(QPen(color, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(rect.center(), 5, 5);
    for (int i=0; i<8; ++i) {
        painter.save();
        painter.translate(rect.center());
        painter.rotate(i * 45);
        painter.drawLine(8, 0, 11, 0);
        painter.restore();
    }
}