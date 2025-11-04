#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTimer>
#include <memory>

#include "CameraManager.h"
#include "ImageStitcher.h"
#include "WoodDetector.h"
#include "ConfigManager.h"
#include "IconProvider.h"

#include "LoadingWidget.h"
#include "ActivationWidget.h"
#include "DashboardWidget.h"
#include "ScanWidget.h"
#include "HistoryWidget.h"
#include "SettingsWidget.h"
#include "NotificationWidget.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    
    void showNotification(const QString& message, NotificationType type);

private slots:
    void onStartupComplete();
    void onActivationSuccess();
    void showDashboard();
    void showScan();
    void showHistory();
    void showSettings();
    void onThemeChanged(const QString& theme);
    void onScanSaved(const QString& scanId);

private:
    void setupUI();
    void createSidebar();
    void createMainContent();
    void applyModernTheme();
    void applyTheme(bool isDark);
    void checkActivationStatus();
    QPushButton* createNavButton(const QString& text);
    void setActiveNavButton(QPushButton* button);
    
    QWidget* centralWidget;
    QHBoxLayout* mainLayout;
    QWidget* sidebar;
    QStackedWidget* contentStack;
    
    QLabel* logoLabel;
    QPushButton* dashboardButton;
    QPushButton* scanButton;
    QPushButton* historyButton;
    QPushButton* settingsButton;
    QPushButton* activeButton;
    
    LoadingWidget* loadingWidget;
    ActivationWidget* activationWidget;
    DashboardWidget* dashboardWidget;
    ScanWidget* scanWidget;
    HistoryWidget* historyWidget;
    SettingsWidget* settingsWidget;
    
    std::unique_ptr<CameraManager> cameraManager;
    std::unique_ptr<ImageStitcher> imageStitcher;
    std::unique_ptr<WoodDetector> woodDetector;
    ConfigManager& config;
    
    QTimer* startupTimer;
    bool isActivated;
    bool isDarkTheme;
};

#endif // MAINWINDOW_H