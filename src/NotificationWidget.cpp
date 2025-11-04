#include "NotificationWidget.h"
#include <QHBoxLayout>
#include <QApplication>
#include <QScreen>
#include <QGraphicsDropShadowEffect>
#include <QEvent>

NotificationWidget::NotificationWidget(const QString& message, NotificationType type, QWidget *parent)
    : QWidget(parent)
    , originalY(0)
{
    setupUI(message, type);
    
    // Auto-close timer - 5 seconds
    autoCloseTimer = new QTimer(this);
    autoCloseTimer->setSingleShot(true);
    autoCloseTimer->setInterval(5000); // 5 seconds
    connect(autoCloseTimer, &QTimer::timeout, this, &NotificationWidget::slideOutAndFade);
    
    // Opacity effect for fade animation
    opacityEffect = new QGraphicsOpacityEffect(this);
    setGraphicsEffect(opacityEffect);
    opacityEffect->setOpacity(1.0);
    
    // Slide down animation
    slideAnimation = new QPropertyAnimation(this, "pos", this);
    slideAnimation->setDuration(500);
    slideAnimation->setEasingCurve(QEasingCurve::InOutQuad);
    
    // Fade animation (runs in parallel with slide)
    fadeAnimation = new QPropertyAnimation(opacityEffect, "opacity", this);
    fadeAnimation->setDuration(500);
    fadeAnimation->setStartValue(1.0);
    fadeAnimation->setEndValue(0.0);
    
    connect(slideAnimation, &QPropertyAnimation::finished, this, &NotificationWidget::closed);
    
    // Make it frameless but keep it as a child widget
    setWindowFlags(Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowWithoutActivating);
    
    // Ensure it stays on top of other widgets
    raise();
}

void NotificationWidget::setupUI(const QString& message, NotificationType type) {
    // Get background color based on type
    QString bgColor = getBackgroundColor(type);
    
    // Create a container widget with background
    QWidget* container = new QWidget(this);
    container->setObjectName("notificationContainer");
    container->setStyleSheet(QString(R"(
        QWidget#notificationContainer {
            background-color: %1;
            border-radius: 12px;
        }
    )").arg(bgColor));
    
    QHBoxLayout* containerLayout = new QHBoxLayout(container);
    containerLayout->setContentsMargins(16, 12, 16, 12);
    containerLayout->setSpacing(12);
    
    // Icon label
    QLabel* iconLabel = new QLabel(getIconText(type), container);
    iconLabel->setStyleSheet("font-size: 20px; background: transparent; color: white;");
    containerLayout->addWidget(iconLabel);
    
    // Message label
    QLabel* messageLabel = new QLabel(message, container);
    messageLabel->setStyleSheet("color: white; font-size: 14px; font-weight: 500; background: transparent;");
    messageLabel->setWordWrap(true);
    containerLayout->addWidget(messageLabel, 1);
    
    // Close button
    QPushButton* closeBtn = new QPushButton("×", container);
    closeBtn->setFixedSize(24, 24);
    closeBtn->setCursor(Qt::PointingHandCursor);
    closeBtn->setStyleSheet(R"(
        QPushButton {
            background: transparent;
            color: white;
            border: none;
            font-size: 20px;
            font-weight: bold;
        }
        QPushButton:hover {
            background: rgba(255, 255, 255, 0.2);
            border-radius: 12px;
        }
    )");
    connect(closeBtn, &QPushButton::clicked, this, &NotificationWidget::onCloseClicked);
    containerLayout->addWidget(closeBtn);
    
    // Main layout
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->addWidget(container);
    setLayout(mainLayout);
    
    setMinimumWidth(320);
    setMaximumWidth(400);
    setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Minimum);
}

QString NotificationWidget::getBackgroundColor(NotificationType type) {
    switch (type) {
        case NotificationType::Success:
            return "#4CAF50"; // Green
        case NotificationType::Error:
            return "#F44336"; // Red
        case NotificationType::Warning:
            return "#FF9800"; // Orange
        default:
            return "#4CAF50";
    }
}

QString NotificationWidget::getIconText(NotificationType type) {
    switch (type) {
        case NotificationType::Success:
            return "✓";
        case NotificationType::Error:
            return "✕";
        case NotificationType::Warning:
            return "⚠";
        default:
            return "ℹ";
    }
}

void NotificationWidget::show() {
    QWidget::show();
    adjustSize();
    raise(); // Bring to front
    originalY = y(); // Store original position
    autoCloseTimer->start();
}

void NotificationWidget::slideOutAndFade() {
    // Slide down animation
    slideAnimation->setStartValue(pos());
    slideAnimation->setEndValue(QPoint(x(), y() + height() + 20)); // Slide down by height + margin
    
    // Start both animations
    slideAnimation->start();
    fadeAnimation->start();
}

void NotificationWidget::onCloseClicked() {
    autoCloseTimer->stop();
    slideOutAndFade();
}

void NotificationWidget::enterEvent(QEvent *event) {
    // Pause the timer when hovering
    if (autoCloseTimer->isActive()) {
        autoCloseTimer->stop();
    }
    QWidget::enterEvent(event);
}

void NotificationWidget::leaveEvent(QEvent *event) {
    // Resume the timer when leaving, with remaining time
    if (slideAnimation->state() != QAbstractAnimation::Running) {
        autoCloseTimer->start();
    }
    QWidget::leaveEvent(event);
}

// NotificationManager implementation
NotificationManager* NotificationManager::m_instance = nullptr;

NotificationManager* NotificationManager::instance() {
    if (!m_instance) {
        m_instance = new NotificationManager();
    }
    return m_instance;
}

void NotificationManager::showNotification(const QString& message, NotificationType type, QWidget* parent) {
    NotificationWidget* notification = new NotificationWidget(message, type, parent);
    
    connect(notification, &NotificationWidget::closed, [this, notification]() {
        removeNotification(notification);
    });
    
    activeNotifications.append(notification);
    repositionNotifications();
    notification->show();
}

void NotificationManager::repositionNotifications() {
    if (activeNotifications.isEmpty()) {
        return;
    }
    
    // Get the parent widget (should be MainWindow)
    QWidget* parent = activeNotifications.first()->parentWidget();
    if (!parent) {
        return;
    }
    
    int spacing = 10;
    int topMargin = 20;
    int rightMargin = 20;
    int currentY = topMargin;
    
    for (NotificationWidget* notification : activeNotifications) {
        // Position at top right of parent widget
        int x = parent->width() - notification->width() - rightMargin;
        int y = currentY;
        
        notification->move(x, y);
        notification->raise(); // Ensure it's on top
        currentY += notification->height() + spacing;
    }
}

void NotificationManager::removeNotification(NotificationWidget* notification) {
    activeNotifications.removeOne(notification);
    notification->deleteLater();
    repositionNotifications();
}

