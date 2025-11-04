#include "MainWindow.h"
#include "DatabaseManager.h"
#include <QApplication>
#include <QSettings>
#include <QPixmap>
#include <QDateTime>
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , config(ConfigManager::getInstance())
    , isActivated(false)
    , isDarkTheme(true)
{
    // Initialize database
    if (!DatabaseManager::instance()->initialize()) {
        QMessageBox::critical(this, "Database Error", 
            "Failed to initialize database. The application may not function correctly.");
    }
    
    cameraManager = std::make_unique<CameraManager>();
    imageStitcher = std::make_unique<ImageStitcher>();
    woodDetector = std::make_unique<WoodDetector>();
    
    setupUI();
    applyModernTheme();
    
    contentStack->setCurrentWidget(loadingWidget);
    loadingWidget->startAnimation();
    
    startupTimer = new QTimer(this);
    startupTimer->setSingleShot(true);
    connect(startupTimer, &QTimer::timeout, this, &MainWindow::onStartupComplete);
    startupTimer->start(1500);
    
    setMinimumSize(1400, 900);
    setWindowTitle("Poltererfassung");
}

MainWindow::~MainWindow() {
    if (cameraManager) {
        cameraManager->release();
    }
}

void MainWindow::showNotification(const QString& message, NotificationType type) {
    NotificationManager::instance()->showNotification(message, type, this);
}

void MainWindow::setupUI() {
    centralWidget = new QWidget(this);
    centralWidget->setObjectName("centralWidget");
    setCentralWidget(centralWidget);
    
    mainLayout = new QHBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    
    createSidebar();
    createMainContent();
    
    mainLayout->addWidget(sidebar);
    mainLayout->addWidget(contentStack, 1);
}

void MainWindow::createSidebar() {
    sidebar = new QWidget(this);
    sidebar->setFixedWidth(240);
    sidebar->setObjectName("sidebar");
    
    QVBoxLayout* sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(16, 20, 16, 20);
    sidebarLayout->setSpacing(8);
    
    logoLabel = new QLabel(sidebar);
    QPixmap logo(":/assets/logo.png");
    logoLabel->setPixmap(logo.scaled(120, 40, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    logoLabel->setAlignment(Qt::AlignLeft);
    logoLabel->setMinimumHeight(60);
    logoLabel->setContentsMargins(4,0,0,0);
    sidebarLayout->addWidget(logoLabel);
    
    sidebarLayout->addSpacing(20);
    
    dashboardButton = createNavButton("Dashboard");
    scanButton = createNavButton("Scan");
    historyButton = createNavButton("Historie");
    
    sidebarLayout->addWidget(dashboardButton);
    sidebarLayout->addWidget(scanButton);
    sidebarLayout->addWidget(historyButton);
    
    sidebarLayout->addStretch();
    
    settingsButton = createNavButton("Einstellungen");
    sidebarLayout->addWidget(settingsButton);
    
    sidebar->setLayout(sidebarLayout);
    
    connect(dashboardButton, &QPushButton::clicked, this, &MainWindow::showDashboard);
    connect(scanButton, &QPushButton::clicked, this, &MainWindow::showScan);
    connect(historyButton, &QPushButton::clicked, this, &MainWindow::showHistory);
    connect(settingsButton, &QPushButton::clicked, this, &MainWindow::showSettings);
}

QPushButton* MainWindow::createNavButton(const QString& text) {
    QPushButton* button = new QPushButton(text, sidebar);
    button->setFont(QFont("Helvetica Neue", 15, QFont::Medium));
    button->setMinimumHeight(48);
    button->setCursor(Qt::PointingHandCursor);
    button->setObjectName("navButton");
    button->setCheckable(true);
    button->setIconSize(QSize(22, 22));
    button->setStyleSheet("text-align: left; padding-left: 12px;");
    return button;
}

void MainWindow::setActiveNavButton(QPushButton* button) {
    dashboardButton->setChecked(false);
    scanButton->setChecked(false);
    historyButton->setChecked(false);
    settingsButton->setChecked(false);
    
    button->setChecked(true);
    activeButton = button;
}

void MainWindow::createMainContent() {
    contentStack = new QStackedWidget(this);
    contentStack->setObjectName("contentStack");
    
    loadingWidget = new LoadingWidget();
    activationWidget = new ActivationWidget();
    dashboardWidget = new DashboardWidget();
    scanWidget = new ScanWidget(imageStitcher.get(), woodDetector.get());
    historyWidget = new HistoryWidget();
    settingsWidget = new SettingsWidget();
    
    contentStack->addWidget(loadingWidget);
    contentStack->addWidget(activationWidget);
    contentStack->addWidget(dashboardWidget);
    contentStack->addWidget(scanWidget);
    contentStack->addWidget(historyWidget);
    contentStack->addWidget(settingsWidget);
    
    connect(activationWidget, &ActivationWidget::activationSuccess, this, &MainWindow::onActivationSuccess);
    connect(settingsWidget, &SettingsWidget::themeChanged, this, &MainWindow::onThemeChanged);
    connect(scanWidget, &ScanWidget::scanSaved, this, &MainWindow::onScanSaved);
    connect(settingsWidget, &SettingsWidget::settingsChanged, this, &MainWindow::applyModernTheme);
}

void MainWindow::checkActivationStatus() {
    QSettings settings("WoodVision", "Poltererfassung");
    isActivated = settings.value("license/activated", false).toBool();
    
    if (isActivated) {
        showDashboard();
    } else {
        contentStack->setCurrentWidget(activationWidget);
    }
}

void MainWindow::onStartupComplete() {
    loadingWidget->stopAnimation();
    checkActivationStatus();
}

void MainWindow::onActivationSuccess() {
    isActivated = true;
    showDashboard();
}

void MainWindow::showDashboard() {
    setActiveNavButton(dashboardButton);
    contentStack->setCurrentWidget(dashboardWidget);
    
    // Refresh dashboard stats from database
    dashboardWidget->refreshStats();
}

void MainWindow::showScan() {
    setActiveNavButton(scanButton);
    contentStack->setCurrentWidget(scanWidget);
}

void MainWindow::showHistory() {
    setActiveNavButton(historyButton);
    contentStack->setCurrentWidget(historyWidget);
}

void MainWindow::showSettings() {
    setActiveNavButton(settingsButton);
    contentStack->setCurrentWidget(settingsWidget);
}

void MainWindow::onThemeChanged(const QString& theme) {
    isDarkTheme = (theme == "Dunkel");
    applyModernTheme();
    settingsWidget->syncSettingsToUI();
}

void MainWindow::onScanSaved(const QString& scanId) {
    historyWidget->loadHistory();
    
    // Refresh dashboard stats when a new scan is saved
    dashboardWidget->refreshStats();
}

void MainWindow::applyModernTheme() {
    QSettings settings("WoodVision", "Poltererfassung");
    isDarkTheme = (settings.value("appearance/theme", "Dunkel").toString() == "Dunkel");
    applyTheme(isDarkTheme);
}

void MainWindow::applyTheme(bool isDark) {
    QString bgPrimary = isDark ? "#121212" : "#FFFFFF";
    QString bgSecondary = isDark ? "#1E1E1E" : "#F0F0F0";
    QString textPrimary = isDark ? "#FFFFFF" : "#000000";
    QString textSecondary = isDark ? "#A0A0A0" : "#666666";
    QString textOnBrand = "#000000";
    QString brandAccent = "#B1C80A";
    QString border = isDark ? "#3A3A3A" : "#E0E0E0";
    
    QString styleSheet = QString(R"(
        QWidget { 
            font-family: "Helvetica Neue", Helvetica, Arial, sans-serif;
            background-color: %1;
            color: %3;
        }
        #sidebar { background-color: %1; }
        #contentStack, #dashboardScrollArea, #dashboardWidget, #dashboardScrollArea > QWidget > QWidget {
             background-color: %1;
        }
        QPushButton#navButton { 
            background-color: transparent; 
            color: %3;
            border: none; 
            border-radius: 10px; 
            font-size: 15px; 
        }
        QPushButton#navButton:hover { background-color: rgba(177, 200, 10, 0.12); }
        QPushButton#navButton:checked { background-color: %4; color: %5; font-weight: 600; }
        
        QFrame#summaryCard, QFrame#statCard {
            background-color: %2;
            border-radius: 12px;
            padding: 20px;
        }
        QFrame#summaryCard { min-height: 150px; }
        QFrame#statCard { min-height: 140px; }
        QLabel#cardTitle {
            color: %6;
            font-size: 14px;
            font-weight: 500;
        }
        QLabel#valueLabel {
            color: %3;
            font-size: 48px;
            font-weight: bold;
        }
        QLabel#cardSubtitle {
            color: %6;
            font-size: 14px;
        }
        QLabel#statValue {
            color: %3;
            font-size: 24px;
            font-weight: bold;
        }
        QLabel#statTitle {
            color: %6;
            font-size: 14px;
        }
        QLabel#sectionHeader {
            font-size: 18px;
            font-weight: 600;
            color: %3;
            padding-top: 10px;
        }
        QListWidget#recentScansList {
            background-color: %2;
            border: none;
            border-radius: 12px;
            padding: 8px;
            min-height: 200px;
        }
        
        /* Scan Widget Styles */
        #scanWidget, #scanWidget > QWidget {
            background-color: %1;
        }
        QLabel#titleLabel { 
            font-size: 28px; 
            font-weight: bold; 
            color: %3;
            margin-bottom: 10px;
        }
        QLabel#fileDragDropArea {
            border: 2px dashed %7;
            border-radius: 16px;
            color: %3 !important;
            font-size: 15px;
            background-color: %2;
            padding: 40px;
        }
        QLabel#fileDragDropArea a {
            color: %3 !important;
        }
        QLabel#fileDragDropArea[dragging="true"] {
            border-color: %4;
            background-color: rgba(177, 200, 10, 0.08);
        }
        QListWidget#photoList { 
            border: none; 
            background-color: transparent; 
        }
        QListWidget#photoList::item {
            background-color: %2;
            border-radius: 12px;
            margin-bottom: 8px;
            padding: 4px;
        }
        QWidget#fileItemWidget {
            background-color: transparent;
        }
        QWidget#fileItemWidget * {
            background-color: transparent;
        }
        QLabel#previewLabel { 
            border-radius: 8px;
            background-color: transparent;
        }
        QLabel#fileNameLabel { 
            font-size: 15px; 
            font-weight: 500; 
            color: %3;
            background-color: transparent;
        }
        QLabel#fileMetaLabel { 
            font-size: 13px; 
            color: %6;
            background-color: transparent;
        }
        QPushButton#subtleButton {
            background-color: transparent;
            color: %6;
            border: 1px solid %7;
            border-radius: 12px;
            padding: 10px 20px;
            font-size: 14px;
            font-weight: 500;
        }
        QPushButton#subtleButton:hover { 
            border-color: %4; 
            color: %4; 
            background-color: rgba(177, 200, 10, 0.05);
        }
        QPushButton {
            background-color: %4; 
            color: %5; 
            border: none; 
            border-radius: 12px;
            padding: 12px 28px; 
            font-weight: 600; 
            font-size: 14px;
        }
        QPushButton:disabled { 
            background-color: %2; 
            color: %6; 
        }
        QPushButton:hover:!disabled { 
            background-color: #C1D520; 
        }
        QLabel#statValue { 
            color: %3; 
            font-size: 24px; 
            font-weight: bold; 
        }
    )").arg(bgPrimary, bgSecondary, textPrimary, brandAccent, textOnBrand, textSecondary, border);
    
    setStyleSheet(styleSheet);

    QColor iconColor = isDark ? Qt::white : Qt::black;
    dashboardButton->setIcon(IconProvider::getDashboardIcon(iconColor));
    scanButton->setIcon(IconProvider::getScanIcon(iconColor));
    historyButton->setIcon(IconProvider::getHistoryIcon(iconColor));
    settingsButton->setIcon(IconProvider::getSettingsIcon(iconColor));
}