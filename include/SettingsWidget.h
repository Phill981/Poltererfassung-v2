#ifndef SETTINGSWIDGET_H
#define SETTINGSWIDGET_H

#include <QWidget>

class QQuickWidget;

class SettingsWidget : public QWidget {
    Q_OBJECT

public:
    explicit SettingsWidget(QWidget *parent = nullptr);
    void syncSettingsToUI();

signals:
    void themeChanged(const QString& theme);
    void settingsChanged();

private slots:
    void syncUIToSettings();

private:
    void setupUI();
    
    QQuickWidget* m_qmlView;
};

#endif // SETTINGSWIDGET_H