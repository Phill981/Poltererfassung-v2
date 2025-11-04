#ifndef NOTIFICATIONWIDGET_H
#define NOTIFICATIONWIDGET_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>
#include <QVBoxLayout>
#include <QList>

enum class NotificationType {
    Success,
    Error,
    Warning
};

class NotificationWidget : public QWidget {
    Q_OBJECT

public:
    explicit NotificationWidget(const QString& message, NotificationType type, QWidget *parent = nullptr);
    void show();

signals:
    void closed();

private slots:
    void slideOutAndFade();
    void onCloseClicked();

protected:
    void enterEvent(QEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    void setupUI(const QString& message, NotificationType type);
    QString getBackgroundColor(NotificationType type);
    QString getIconText(NotificationType type);
    
    QTimer* autoCloseTimer;
    QPropertyAnimation* slideAnimation;
    QPropertyAnimation* fadeAnimation;
    QGraphicsOpacityEffect* opacityEffect;
    int originalY;
};

class NotificationManager : public QObject {
    Q_OBJECT

public:
    static NotificationManager* instance();
    void showNotification(const QString& message, NotificationType type, QWidget* parent);

private:
    NotificationManager() {}
    void repositionNotifications();
    void removeNotification(NotificationWidget* notification);

    QList<NotificationWidget*> activeNotifications;
    static NotificationManager* m_instance;
};

#endif // NOTIFICATIONWIDGET_H

