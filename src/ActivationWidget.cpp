#include "ActivationWidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPixmap>
#include <QMessageBox>
#include <QSettings>
#include <QDateTime>

ActivationWidget::ActivationWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
}

void ActivationWidget::setupUI() {
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setAlignment(Qt::AlignCenter);
    mainLayout->setSpacing(30);
    mainLayout->setContentsMargins(50, 50, 50, 50);
    
    // Central content widget with max width
    QWidget* contentWidget = new QWidget(this);
    contentWidget->setMaximumWidth(500);
    QVBoxLayout* contentLayout = new QVBoxLayout(contentWidget);
    contentLayout->setSpacing(20);
    
    // Logo
    logoLabel = new QLabel(this);
    QPixmap logo("assets/logo.png");
    if (!logo.isNull()) {
        logoLabel->setPixmap(logo.scaled(100, 100, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
    logoLabel->setAlignment(Qt::AlignCenter);
    contentLayout->addWidget(logoLabel);
    
    // Title
    titleLabel = new QLabel("Activate Wood Vision App", this);
    QFont titleFont("Helvetica Neue", 24, QFont::Bold);
    titleLabel->setFont(titleFont);
    titleLabel->setAlignment(Qt::AlignCenter);
    contentLayout->addWidget(titleLabel);
    
    // Instruction
    instructionLabel = new QLabel("Please enter your license key to activate the application:", this);
    QFont instructionFont("Helvetica Neue", 14);
    instructionLabel->setFont(instructionFont);
    instructionLabel->setAlignment(Qt::AlignCenter);
    instructionLabel->setWordWrap(true);
    contentLayout->addWidget(instructionLabel);
    
    // License input
    licenseInput = new QLineEdit(this);
    licenseInput->setPlaceholderText("XXXX-XXXX-XXXX-XXXX");
    licenseInput->setFont(QFont("Helvetica Neue", 14));
    licenseInput->setMinimumHeight(45);
    licenseInput->setAlignment(Qt::AlignCenter);
    contentLayout->addWidget(licenseInput);
    
    // Error label
    errorLabel = new QLabel(this);
    errorLabel->setFont(QFont("Helvetica Neue", 12));
    errorLabel->setAlignment(Qt::AlignCenter);
    errorLabel->setWordWrap(true);
    errorLabel->setStyleSheet("QLabel { color: #ff4444; }");
    errorLabel->hide();
    contentLayout->addWidget(errorLabel);
    
    // Activate button
    activateButton = new QPushButton("Activate", this);
    activateButton->setFont(QFont("Helvetica Neue", 16, QFont::Bold));
    activateButton->setMinimumHeight(50);
    activateButton->setCursor(Qt::PointingHandCursor);
    contentLayout->addWidget(activateButton);
    
    mainLayout->addWidget(contentWidget);
    setLayout(mainLayout);
    
    // Connect signals
    connect(activateButton, &QPushButton::clicked, this, &ActivationWidget::onActivateClicked);
    connect(licenseInput, &QLineEdit::returnPressed, this, &ActivationWidget::onActivateClicked);
}

void ActivationWidget::onActivateClicked() {
    QString licenseKey = licenseInput->text().trimmed();
    
    if (licenseKey.isEmpty()) {
        errorLabel->setText("Please enter a license key.");
        errorLabel->show();
        return;
    }
    
    if (validateLicenseKey(licenseKey)) {
        // Save license key
        QSettings settings("WoodVision", "WoodVisionApp");
        settings.setValue("license/key", licenseKey);
        settings.setValue("license/activated", true);
        settings.setValue("license/activationDate", QDateTime::currentDateTime());
        
        emit activationSuccess();
    } else {
        errorLabel->setText("Invalid license key. Please check and try again.");
        errorLabel->show();
        emit activationFailed("Invalid license key");
    }
}

bool ActivationWidget::validateLicenseKey(const QString& key) {
    // Simple validation - in production, this would validate against a server
    // For now, accept any key in format XXXX-XXXX-XXXX-XXXX or just return true for demo
    if (key.length() >= 4) {
        return true; // Demo mode: accept any key with at least 4 characters
    }
    
    // Production validation would check:
    // - Format (e.g., XXXX-XXXX-XXXX-XXXX)
    // - Server validation
    // - Expiry date
    return false;
}

