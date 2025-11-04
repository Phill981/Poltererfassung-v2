#include "LoadingWidget.h"
#include <QVBoxLayout>
#include <QPixmap>

LoadingWidget::LoadingWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
}

void LoadingWidget::setupUI() {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setAlignment(Qt::AlignCenter);
    layout->setSpacing(30);
    
    // Logo
    logoLabel = new QLabel(this);
    QPixmap logo("assets/logo.png");
    if (!logo.isNull()) {
        logoLabel->setPixmap(logo.scaled(128, 128, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
    logoLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(logoLabel);
    
    // Loading text
    loadingLabel = new QLabel("Loading Wood Vision App...", this);
    QFont font("Helvetica Neue", 18);
    loadingLabel->setFont(font);
    loadingLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(loadingLabel);
    
    // Spinner/progress indicator
    spinnerLabel = new QLabel("●●●", this);
    QFont spinnerFont("Helvetica Neue", 24);
    spinnerLabel->setFont(spinnerFont);
    spinnerLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(spinnerLabel);
    
    setLayout(layout);
}

void LoadingWidget::startAnimation() {
    // Simple animation could be added here
    spinnerLabel->setText("●●●");
}

void LoadingWidget::stopAnimation() {
    spinnerLabel->setText("");
}

