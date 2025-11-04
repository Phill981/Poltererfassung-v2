#include "HistoryWidget.h"
#include "DatabaseManager.h"
#include "IconProvider.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QDateTime>
#include <QMessageBox>
#include <QHeaderView>
#include <QFile>
#include <QRegExp>
#include <QDebug>
#include <QScrollArea>
#include <QLineEdit>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QDialog>
#include <opencv2/opencv.hpp>

// HistoryDetailWidget implementation
HistoryDetailWidget::HistoryDetailWidget(QWidget *parent)
    : QWidget(parent)
    , showingAnalyzedImage(false)
{
    setupUI();
}

void HistoryDetailWidget::setupUI() {
    // Main layout with scroll area
    QVBoxLayout* outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(0, 0, 0, 0);
    outerLayout->setSpacing(0);
    
    // Scroll area to prevent image compression
    QScrollArea* scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    
    // Content widget
    QWidget* contentWidget = new QWidget();
    QVBoxLayout* mainLayout = new QVBoxLayout(contentWidget);
    mainLayout->setSpacing(24);
    mainLayout->setContentsMargins(48, 48, 48, 48);
    
    // Header with back button
    QHBoxLayout* headerLayout = new QHBoxLayout();
    backButton = new QPushButton(" Zurück zur Historie", this);
    backButton->setIcon(QIcon(IconProvider::getBackIcon(20)));
    backButton->setObjectName("subtleButton");
    backButton->setMaximumWidth(220);
    headerLayout->addWidget(backButton);
    headerLayout->addStretch();
    mainLayout->addLayout(headerLayout);
    
    // Scan title (just the title, no grey box)
    QLabel* scanTitleLabel = new QLabel(this);
    scanTitleLabel->setObjectName("titleLabel");
    scanTitleLabel->setStyleSheet("background: transparent; font-size: 24px;");
    mainLayout->addWidget(scanTitleLabel);
    
    QLabel* scanIdLabel = new QLabel(this);
    scanIdLabel->setObjectName("sectionHeader");
    scanIdLabel->setStyleSheet("background: transparent; font-size: 14px; padding-top: 0px; color: #A0A0A0;");
    mainLayout->addWidget(scanIdLabel);
    
    // Image container with toggle button overlay
    imageContainer = new QWidget(this);
    QVBoxLayout* imageContainerLayout = new QVBoxLayout(imageContainer);
    imageContainerLayout->setContentsMargins(0, 0, 0, 0);
    imageContainerLayout->setSpacing(0);
    
    // Image wrapper for toggle button positioning
    QWidget* imageWrapper = new QWidget(imageContainer);
    imageWrapper->setFixedSize(800, 500); // Fixed size to prevent compression
    
    // Image label
    imageLabel = new QLabel(imageWrapper);
    imageLabel->setFixedSize(800, 500);
    imageLabel->setAlignment(Qt::AlignCenter);
    imageLabel->setStyleSheet("border: 1px solid #3A3A3A; background-color: transparent; border-radius: 8px;");
    imageLabel->setScaledContents(false);
    
    // Toggle button (positioned at top-right)
    imageToggleButton = new QPushButton("Analyseansicht", imageWrapper);
    imageToggleButton->setFixedSize(150, 36);
    imageToggleButton->move(640, 10);
    imageToggleButton->setCursor(Qt::PointingHandCursor);
    imageToggleButton->setStyleSheet(R"(
        QPushButton {
            background-color: rgba(30, 30, 30, 0.9);
            color: white;
            border: 1px solid #3A3A3A;
            border-radius: 8px;
            padding: 8px 16px;
            font-size: 13px;
            font-weight: 500;
        }
        QPushButton:hover {
            background-color: rgba(177, 200, 10, 0.9);
            color: black;
            border-color: #B1C80A;
        }
    )");
    imageToggleButton->raise(); // Ensure it's on top
    connect(imageToggleButton, &QPushButton::clicked, this, &HistoryDetailWidget::toggleImageView);
    
    imageContainerLayout->addWidget(imageWrapper);
    mainLayout->addWidget(imageContainer);
    
    // Store scan info label references for later
    mainLayout->setProperty("titleLabel", QVariant::fromValue<QObject*>(scanTitleLabel));
    mainLayout->setProperty("idLabel", QVariant::fromValue<QObject*>(scanIdLabel));
    
    // Statistics grid
    QGridLayout* statsGrid = new QGridLayout();
    statsGrid->setSpacing(30);
    
    // Row 1: Date, Stems, Area, Volume
    QVBoxLayout* dateCol = new QVBoxLayout();
    QLabel* dateTitle = new QLabel("Datum & Zeit", this);
    dateTitle->setObjectName("statTitle");
    dateCol->addWidget(dateTitle);
    dateLabel = new QLabel(this);
    dateLabel->setObjectName("statValue");
    dateCol->addWidget(dateLabel);
    statsGrid->addLayout(dateCol, 0, 0);
    
    QVBoxLayout* logsCol = new QVBoxLayout();
    QLabel* logsTitle = new QLabel("Stämme", this);
    logsTitle->setObjectName("statTitle");
    logsCol->addWidget(logsTitle);
    logCountLabel = new QLabel(this);
    logCountLabel->setObjectName("statValue");
    logsCol->addWidget(logCountLabel);
    statsGrid->addLayout(logsCol, 0, 1);
    
    QVBoxLayout* areaCol = new QVBoxLayout();
    QLabel* areaTitle = new QLabel("Fläche", this);
    areaTitle->setObjectName("statTitle");
    areaCol->addWidget(areaTitle);
    QLabel* areaLabel = new QLabel(this);
    areaLabel->setObjectName("statValue");
    areaLabel->setProperty("areaLabel", true);
    areaCol->addWidget(areaLabel);
    statsGrid->addLayout(areaCol, 0, 2);
    
    QVBoxLayout* volumeCol = new QVBoxLayout();
    QLabel* volumeTitle = new QLabel("Volumen", this);
    volumeTitle->setObjectName("statTitle");
    volumeCol->addWidget(volumeTitle);
    volumeLabel = new QLabel(this);
    volumeLabel->setObjectName("statValue");
    volumeCol->addWidget(volumeLabel);
    statsGrid->addLayout(volumeCol, 0, 3);
    
    // Row 2: Accuracy, Status, GPS
    QVBoxLayout* accuracyCol = new QVBoxLayout();
    QLabel* accuracyTitle = new QLabel("KI-Genauigkeit", this);
    accuracyTitle->setObjectName("statTitle");
    accuracyCol->addWidget(accuracyTitle);
    accuracyLabel = new QLabel(this);
    accuracyLabel->setObjectName("statValue");
    accuracyCol->addWidget(accuracyLabel);
    statsGrid->addLayout(accuracyCol, 1, 0);
    
    QVBoxLayout* statusCol = new QVBoxLayout();
    QLabel* statusTitle = new QLabel("Status", this);
    statusTitle->setObjectName("statTitle");
    statusCol->addWidget(statusTitle);
    QLabel* statusLabel = new QLabel(this);
    statusLabel->setObjectName("statValue");
    statusLabel->setProperty("statusLabel", true);
    statusLabel->setStyleSheet("font-size: 16px;");
    statusCol->addWidget(statusLabel);
    statsGrid->addLayout(statusCol, 1, 1);
    
    QVBoxLayout* gpsCol = new QVBoxLayout();
    QLabel* gpsTitle = new QLabel("GPS Koordinaten", this);
    gpsTitle->setObjectName("statTitle");
    gpsCol->addWidget(gpsTitle);
    QLabel* gpsLabel = new QLabel(this);
    gpsLabel->setObjectName("statValue");
    gpsLabel->setProperty("gpsLabel", true);
    gpsLabel->setStyleSheet("font-size: 14px;");
    gpsCol->addWidget(gpsLabel);
    statsGrid->addLayout(gpsCol, 1, 2, 1, 2);
    
    mainLayout->addLayout(statsGrid);
    
    // Store grid reference for later access
    mainLayout->setProperty("statsGrid", QVariant::fromValue<QObject*>(statsGrid));
    
    // Location field
    QVBoxLayout* locationCol = new QVBoxLayout();
    QLabel* locationTitle = new QLabel("Standort", this);
    locationTitle->setObjectName("statTitle");
    locationCol->addWidget(locationTitle);
    locationLabel = new QLabel(this);
    locationLabel->setObjectName("statValue");
    locationLabel->setStyleSheet("font-size: 16px;");
    locationCol->addWidget(locationLabel);
    statsGrid->addLayout(locationCol, 2, 0, 1, 2);
    
    mainLayout->addSpacing(20);
    
    // Action buttons
    QHBoxLayout* buttonRow = new QHBoxLayout();
    
    editButton = new QPushButton(" Bearbeiten", this);
    editButton->setIcon(QIcon(IconProvider::getEditIcon(20)));
    editButton->setMinimumHeight(40);
    editButton->setObjectName("subtleButton");
    buttonRow->addWidget(editButton);
    
    exportButton = new QPushButton(" Bericht exportieren", this);
    exportButton->setIcon(QIcon(IconProvider::getExportIcon(20)));
    exportButton->setMinimumHeight(40);
    exportButton->setObjectName("subtleButton");
    buttonRow->addWidget(exportButton);
    
    deleteButton = new QPushButton(" Scan löschen", this);
    deleteButton->setIcon(QIcon(IconProvider::getDeleteIcon(20)));
    deleteButton->setMinimumHeight(40);
    deleteButton->setStyleSheet("QPushButton { background-color: #F44336; color: white; }");
    buttonRow->addWidget(deleteButton);
    
    buttonRow->addStretch();
    mainLayout->addLayout(buttonRow);
    
    mainLayout->addStretch();
    
    // Set the content widget and scroll area
    contentWidget->setLayout(mainLayout);
    scrollArea->setWidget(contentWidget);
    outerLayout->addWidget(scrollArea);
    setLayout(outerLayout);
    
    // Connect signals
    connect(backButton, &QPushButton::clicked, this, &HistoryDetailWidget::backClicked);
    connect(editButton, &QPushButton::clicked, this, &HistoryDetailWidget::onEditClicked);
    connect(deleteButton, &QPushButton::clicked, this, &HistoryDetailWidget::onDeleteClicked);
}

QImage HistoryDetailWidget::cvMatToQImage(const cv::Mat& mat) {
    if (mat.empty()) return QImage();
    
    cv::Mat rgb;
    if (mat.channels() == 1) {
        cv::cvtColor(mat, rgb, cv::COLOR_GRAY2RGB);
    } else if (mat.channels() == 3) {
        cv::cvtColor(mat, rgb, cv::COLOR_BGR2RGB);
    } else {
        return QImage();
    }
    
    QImage qimg(rgb.data, rgb.cols, rgb.rows, rgb.step, QImage::Format_RGB888);
    return qimg.copy();
}

void HistoryDetailWidget::toggleImageView() {
    showingAnalyzedImage = !showingAnalyzedImage;
    loadAndDisplayImage(showingAnalyzedImage);
    
    // Update button text
    if (showingAnalyzedImage) {
        imageToggleButton->setText("Originalansicht");
    } else {
        imageToggleButton->setText("Analyseansicht");
    }
}

void HistoryDetailWidget::onEditClicked() {
    // Create edit dialog
    QDialog dialog(this);
    dialog.setWindowTitle("Scan bearbeiten");
    dialog.setMinimumWidth(500);
    
    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    layout->setSpacing(20);
    layout->setContentsMargins(30, 30, 30, 30);
    
    // Name field
    QLabel* nameLabel = new QLabel("Scan-Name:", &dialog);
    nameLabel->setStyleSheet("font-size: 14px; font-weight: 600;");
    layout->addWidget(nameLabel);
    
    QLineEdit* nameEdit = new QLineEdit(&dialog);
    nameEdit->setText(currentScan.scanName);
    nameEdit->setMinimumHeight(40);
    layout->addWidget(nameEdit);
    
    // Location field
    QLabel* locationLabel = new QLabel("Standort:", &dialog);
    locationLabel->setStyleSheet("font-size: 14px; font-weight: 600;");
    layout->addWidget(locationLabel);
    
    QLineEdit* locationEdit = new QLineEdit(&dialog);
    locationEdit->setText(currentScan.location);
    locationEdit->setPlaceholderText("z.B. Wald Sektion A, Waldstück Musterstadt");
    locationEdit->setMinimumHeight(40);
    layout->addWidget(locationEdit);
    
    // Corrected stems field
    QLabel* stemsLabel = new QLabel("Stämme (korrigiert):", &dialog);
    stemsLabel->setStyleSheet("font-size: 14px; font-weight: 600;");
    layout->addWidget(stemsLabel);
    
    QSpinBox* stemsEdit = new QSpinBox(&dialog);
    stemsEdit->setMinimum(0);
    stemsEdit->setMaximum(10000);
    stemsEdit->setValue(currentScan.analysis.finalStems());
    stemsEdit->setMinimumHeight(40);
    layout->addWidget(stemsEdit);
    
    // Corrected volume field
    QLabel* volumeLabel = new QLabel("Volumen (korrigiert, m³):", &dialog);
    volumeLabel->setStyleSheet("font-size: 14px; font-weight: 600;");
    layout->addWidget(volumeLabel);
    
    QDoubleSpinBox* volumeEdit = new QDoubleSpinBox(&dialog);
    volumeEdit->setMinimum(0);
    volumeEdit->setMaximum(10000);
    volumeEdit->setDecimals(2);
    volumeEdit->setValue(currentScan.analysis.finalVolume());
    volumeEdit->setMinimumHeight(40);
    layout->addWidget(volumeEdit);
    
    layout->addSpacing(10);
    
    // Buttons
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    
    QPushButton* cancelBtn = new QPushButton("Abbrechen", &dialog);
    cancelBtn->setObjectName("subtleButton");
    cancelBtn->setMinimumHeight(40);
    cancelBtn->setMinimumWidth(120);
    connect(cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);
    buttonLayout->addWidget(cancelBtn);
    
    QPushButton* saveBtn = new QPushButton("Speichern", &dialog);
    saveBtn->setMinimumHeight(40);
    saveBtn->setMinimumWidth(120);
    connect(saveBtn, &QPushButton::clicked, &dialog, &QDialog::accept);
    buttonLayout->addWidget(saveBtn);
    
    layout->addLayout(buttonLayout);
    
    if (dialog.exec() == QDialog::Accepted) {
        // Update scan
        currentScan.scanName = nameEdit->text();
        currentScan.location = locationEdit->text();
        currentScan.analysis.correctedStems = stemsEdit->value();
        currentScan.analysis.correctedVolume = volumeEdit->value();
        currentScan.updatedAt = QDateTime::currentDateTime();
        
        // Save to database
        DatabaseManager::instance()->updateScan(currentScan);
        
        // Emit signal and refresh view
        emit scanEdited(currentScan);
        showScan(currentScan);
        
        qDebug() << "[HistoryDetail] Scan edited:" << currentScan.id;
    }
}

void HistoryDetailWidget::onDeleteClicked() {
    QMessageBox::StandardButton reply = QMessageBox::question(
        this, "Scan löschen",
        "Möchten Sie diesen Scan wirklich löschen?\n\nDiese Aktion kann nicht rückgängig gemacht werden.",
        QMessageBox::Yes | QMessageBox::No
    );
    
    if (reply == QMessageBox::Yes) {
        emit deleteClicked(currentScan.id);
    }
}

void HistoryDetailWidget::loadAndDisplayImage(bool showAnalyzed) {
    QString imagePath;
    
    if (showAnalyzed) {
        imagePath = ScanStorageManager::instance()->getAnalyzedImagePath(currentScan.id);
        qDebug() << "[HistoryDetail] Loading analyzed image:" << imagePath;
    } else {
        imagePath = ScanStorageManager::instance()->getStitchedImagePath(currentScan.id);
        qDebug() << "[HistoryDetail] Loading stitched image:" << imagePath;
    }
    
    if (QFile::exists(imagePath)) {
        cv::Mat img = cv::imread(imagePath.toStdString());
        if (!img.empty()) {
            QImage qimg = cvMatToQImage(img);
            QPixmap pixmap = QPixmap::fromImage(qimg);
            pixmap = pixmap.scaled(800, 500, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            imageLabel->setPixmap(pixmap);
            qDebug() << "[HistoryDetail] Image loaded successfully";
        } else {
            qDebug() << "[HistoryDetail] Failed to load image from file";
            imageLabel->setText("Bild konnte nicht geladen werden");
        }
    } else {
        // If analyzed image doesn't exist, fall back to stitched
        if (showAnalyzed) {
            qDebug() << "[HistoryDetail] Analyzed image not available, showing stitched";
            loadAndDisplayImage(false);
            imageToggleButton->setText("Analyseansicht");
            showingAnalyzedImage = false;
        } else {
            qDebug() << "[HistoryDetail] Image file does not exist";
            imageLabel->setText("Kein Bild verfügbar");
        }
    }
}

void HistoryDetailWidget::showScan(const Scan& scan) {
    currentScan = scan;
    showingAnalyzedImage = false; // Reset to original view
    
    qDebug() << "[HistoryDetail] Showing scan:" << scan.scanName << "(" << scan.id << ")";
    
    // Update title and ID through scroll area
    QScrollArea* scrollArea = findChild<QScrollArea*>();
    if (scrollArea && scrollArea->widget()) {
        QVBoxLayout* mainLayout = qobject_cast<QVBoxLayout*>(scrollArea->widget()->layout());
        if (mainLayout) {
            QLabel* titleLabel = qobject_cast<QLabel*>(mainLayout->property("titleLabel").value<QObject*>());
            QLabel* idLabel = qobject_cast<QLabel*>(mainLayout->property("idLabel").value<QObject*>());
            
            if (titleLabel) {
                titleLabel->setText(scan.scanName);
            }
            
            if (idLabel) {
                QString idText = QString("ID: %1 • %2 Quellbilder")
                    .arg(scan.id)
                    .arg(scan.sourceImageIDs.size());
                
                if (scan.wasEdited()) {
                    idText += QString(" • Bearbeitet am %1").arg(scan.updatedAt.toString("dd.MM.yyyy HH:mm"));
                }
                
                idLabel->setText(idText);
            }
        }
    }
    
    // Load and display stitched image (original view)
    imageToggleButton->setText("Analyseansicht");
    loadAndDisplayImage(false);
    
    // Update statistics
    dateLabel->setText(scan.createdAt.toString("dd.MM.yyyy\nHH:mm"));
    
    // Show final values (corrected if available, otherwise AI detected)
    int finalStems = scan.analysis.finalStems();
    double finalArea = scan.analysis.finalArea();
    double finalVolume = scan.analysis.finalVolume();
    
    logCountLabel->setText(QString::number(finalStems));
    volumeLabel->setText(QString("%1 m³").arg(finalVolume, 0, 'f', 2));
    
    // Find and update area label through scroll area
    QGridLayout* statsGrid = nullptr;
    if (scrollArea && scrollArea->widget()) {
        QVBoxLayout* contentLayout = qobject_cast<QVBoxLayout*>(scrollArea->widget()->layout());
        if (contentLayout) {
            statsGrid = qobject_cast<QGridLayout*>(contentLayout->property("statsGrid").value<QObject*>());
        }
    }
    
    if (statsGrid) {
        for (int i = 0; i < statsGrid->count(); ++i) {
            QLayoutItem* item = statsGrid->itemAt(i);
            if (item && item->layout()) {
                QVBoxLayout* col = qobject_cast<QVBoxLayout*>(item->layout());
                if (col && col->count() > 1) {
                    QLabel* valueLabel = qobject_cast<QLabel*>(col->itemAt(1)->widget());
                    if (valueLabel && valueLabel->property("areaLabel").toBool()) {
                        valueLabel->setText(QString("%1 m²").arg(finalArea, 0, 'f', 2));
                    }
                    if (valueLabel && valueLabel->property("statusLabel").toBool()) {
                        QString status = scan.analysis.wasCorrected() ? "✓ Korrigiert" : "KI-Erkennung";
                        valueLabel->setText(status);
                        if (scan.analysis.wasCorrected()) {
                            valueLabel->setStyleSheet("font-size: 16px; color: #B1C80A;");
                        } else {
                            valueLabel->setStyleSheet("font-size: 16px;");
                        }
                    }
                    if (valueLabel && valueLabel->property("gpsLabel").toBool()) {
                        QString gps = scan.gpsCoordinates();
                        valueLabel->setText(gps.isEmpty() ? "Nicht verfügbar" : gps);
                    }
                }
            }
        }
    }
    
    // Accuracy
    if (scan.analysis.aiConfidence >= 0) {
        accuracyLabel->setText(QString("%1%").arg(int(scan.analysis.aiConfidence * 100)));
    } else {
        accuracyLabel->setText("N/A");
    }
    
    // Location
    if (!scan.location.isEmpty()) {
        locationLabel->setText(scan.location);
    } else {
        locationLabel->setText("Nicht angegeben");
        locationLabel->setStyleSheet("font-size: 16px; color: #666666; font-style: italic;");
    }
    
    qDebug() << "[HistoryDetail] Displayed values - Stems:" << finalStems 
             << "Area:" << finalArea << "Volume:" << finalVolume 
             << "Corrected:" << scan.analysis.wasCorrected();
}

// HistoryWidget implementation
HistoryWidget::HistoryWidget(QWidget *parent)
    : QWidget(parent)
    , currentPage(0)
    , itemsPerPage(25)
    , totalPages(0)
{
    setupUI();
    loadHistory();
}

void HistoryWidget::setupUI() {
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    
    viewStack = new QStackedWidget(this);
    
    // List view
    listView = new QWidget();
    QVBoxLayout* listLayout = new QVBoxLayout(listView);
    listLayout->setSpacing(24);
    listLayout->setContentsMargins(48, 48, 48, 48);
    
    // Title
    QLabel* title = new QLabel("Scan Historie", this);
    title->setObjectName("titleLabel");
    listLayout->addWidget(title);
    
    // Search and filter row
    QHBoxLayout* filterRow = new QHBoxLayout();
    filterRow->setSpacing(12);
    
    searchBox = new QLineEdit(this);
    searchBox->setPlaceholderText("Scans durchsuchen...");
    searchBox->setMinimumHeight(40);
    searchBox->setStyleSheet("QLineEdit { padding: 8px 12px; border-radius: 8px; border: 1px solid #3A3A3A; background: #1E1E1E; }");
    filterRow->addWidget(searchBox, 2);
    
    filterCombo = new QComboBox(this);
    filterCombo->addItem("Alle Scans");
    filterCombo->addItem("Heute");
    filterCombo->addItem("Letzte 7 Tage");
    filterCombo->addItem("Letzte 30 Tage");
    filterCombo->setMinimumHeight(40);
    filterCombo->setStyleSheet("QComboBox { padding: 8px 12px; border-radius: 8px; border: 1px solid #3A3A3A; background: #1E1E1E; }");
    filterRow->addWidget(filterCombo, 1);
    
    listLayout->addLayout(filterRow);
    
    // Table container with grey background
    QFrame* tableContainer = new QFrame(this);
    tableContainer->setObjectName("summaryCard");
    tableContainer->setStyleSheet("QFrame#summaryCard { background-color: #1E1E1E; border-radius: 12px; padding: 16px; }");
    
    QVBoxLayout* tableLayout = new QVBoxLayout(tableContainer);
    tableLayout->setContentsMargins(0, 0, 0, 0);
    
    // Scans table
    scanTable = new QTableWidget(this);
    scanTable->setObjectName("scanHistoryTable");
    scanTable->setColumnCount(6);
    scanTable->setHorizontalHeaderLabels({"Scan Name", "Location", "Stämme", "Genauigkeit", "ID", "Zeitpunkt"});
    scanTable->horizontalHeader()->setStretchLastSection(true);
    scanTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch); // Name
    scanTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents); // Location
    scanTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents); // Stämme
    scanTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents); // Genauigkeit
    scanTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents); // ID
    scanTable->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents); // Zeitpunkt
    scanTable->verticalHeader()->setVisible(false);
    scanTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    scanTable->setSelectionMode(QAbstractItemView::SingleSelection);
    scanTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    scanTable->setShowGrid(false);
    scanTable->setAlternatingRowColors(false);
    scanTable->setStyleSheet(R"(
        QTableWidget#scanHistoryTable {
            background-color: transparent;
            border: none;
        }
        QTableWidget#scanHistoryTable::item {
            padding: 12px;
            border-bottom: 1px solid #2A2A2A;
        }
        QTableWidget#scanHistoryTable::item:hover {
            background-color: rgba(177, 200, 10, 0.12);
        }
        QTableWidget#scanHistoryTable::item:selected {
            background-color: rgba(177, 200, 10, 0.2);
        }
        QHeaderView::section {
            background-color: transparent;
            color: #A0A0A0;
            padding: 12px;
            border: none;
            border-bottom: 2px solid #3A3A3A;
            font-weight: 600;
            font-size: 14px;
        }
    )");
    
    tableLayout->addWidget(scanTable);
    listLayout->addWidget(tableContainer);
    
    // Pagination controls with icons
    QHBoxLayout* paginationLayout = new QHBoxLayout();
    paginationLayout->setSpacing(12);
    paginationLayout->addStretch();
    
    firstPageBtn = new QPushButton(" Erste");
    firstPageBtn->setIcon(QIcon(IconProvider::getBackIcon(16)));
    firstPageBtn->setObjectName("subtleButton");
    firstPageBtn->setMinimumHeight(40);
    firstPageBtn->setToolTip("Erste Seite");
    paginationLayout->addWidget(firstPageBtn);
    
    prevPageBtn = new QPushButton(" Zurück");
    prevPageBtn->setIcon(QIcon(IconProvider::getBackIcon(16)));
    prevPageBtn->setObjectName("subtleButton");
    prevPageBtn->setMinimumHeight(40);
    prevPageBtn->setToolTip("Vorherige Seite");
    paginationLayout->addWidget(prevPageBtn);
    
    pageInfoLabel = new QLabel("Seite 1 von 1", this);
    pageInfoLabel->setAlignment(Qt::AlignCenter);
    pageInfoLabel->setMinimumWidth(200);
    pageInfoLabel->setStyleSheet("font-size: 14px; font-weight: 600; color: #B1C80A;");
    paginationLayout->addWidget(pageInfoLabel);
    
    nextPageBtn = new QPushButton("Weiter ");
    nextPageBtn->setIcon(QIcon(IconProvider::getForwardIcon(16)));
    nextPageBtn->setLayoutDirection(Qt::RightToLeft); // Icon on right
    nextPageBtn->setObjectName("subtleButton");
    nextPageBtn->setMinimumHeight(40);
    nextPageBtn->setToolTip("Nächste Seite");
    paginationLayout->addWidget(nextPageBtn);
    
    lastPageBtn = new QPushButton("Letzte ");
    lastPageBtn->setIcon(QIcon(IconProvider::getForwardIcon(16)));
    lastPageBtn->setLayoutDirection(Qt::RightToLeft); // Icon on right
    lastPageBtn->setObjectName("subtleButton");
    lastPageBtn->setMinimumHeight(40);
    lastPageBtn->setToolTip("Letzte Seite");
    paginationLayout->addWidget(lastPageBtn);
    
    paginationLayout->addStretch();
    listLayout->addLayout(paginationLayout);
    
    // Connect pagination signals
    connect(firstPageBtn, &QPushButton::clicked, this, &HistoryWidget::goToFirstPage);
    connect(prevPageBtn, &QPushButton::clicked, this, &HistoryWidget::goToPreviousPage);
    connect(nextPageBtn, &QPushButton::clicked, this, &HistoryWidget::goToNextPage);
    connect(lastPageBtn, &QPushButton::clicked, this, &HistoryWidget::goToLastPage);
    
    listLayout->addWidget(tableContainer);
    
    viewStack->addWidget(listView);
    
    // Detail view
    detailView = new HistoryDetailWidget();
    viewStack->addWidget(detailView);
    
    mainLayout->addWidget(viewStack);
    setLayout(mainLayout);
    
    // Connect signals
    connect(searchBox, &QLineEdit::textChanged, this, &HistoryWidget::onSearchTextChanged);
    connect(filterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            this, &HistoryWidget::onFilterChanged);
    connect(scanTable, &QTableWidget::cellClicked, this, &HistoryWidget::onScanRowClicked);
    connect(detailView, &HistoryDetailWidget::backClicked, this, &HistoryWidget::onBackFromDetail);
    connect(detailView, &HistoryDetailWidget::deleteClicked, this, &HistoryWidget::onDeleteScan);
    connect(detailView, &HistoryDetailWidget::scanEdited, [this](const Scan&) {
        loadHistory(); // Reload history after edit
    });
}

void HistoryWidget::loadDemoData() {
    allScans.clear();
    
    // Demo Scan 1
    Scan scan1;
    scan1.id = "550e8400-e29b-41d4-a716-446655440001";
    scan1.scanName = "Holzpolter Waldgebiet A";
    scan1.createdAt = QDateTime::currentDateTime().addDays(-1);
    scan1.updatedAt = QDateTime();
    scan1.latitude = -999.0;
    scan1.longitude = -999.0;
    scan1.processedImageID = "7c9e6679-7425-40de-944b-e07fc1f90ae1";
    scan1.previewImageName = "thumbnail.jpg";
    scan1.imageRotation = 0;
    scan1.analysis.detectedStems = 42;
    scan1.analysis.detectedArea = 6.3;
    scan1.analysis.estimatedVolume = 18.5;
    scan1.analysis.aiConfidence = 0.94;
    scan1.analysis.analysisDate = scan1.createdAt;
    scan1.analysis.correctedStems = -1;
    scan1.analysis.correctedArea = -1.0;
    scan1.analysis.correctedVolume = -1.0;
    scan1.analysis.lastEditedAt = QDateTime();
    
    // Demo Scan 2
    Scan scan2;
    scan2.id = "550e8400-e29b-41d4-a716-446655440002";
    scan2.scanName = "Polter Sektion B-2";
    scan2.createdAt = QDateTime::currentDateTime().addDays(-2);
    scan2.updatedAt = QDateTime();
    scan2.latitude = -999.0;
    scan2.longitude = -999.0;
    scan2.processedImageID = "7c9e6679-7425-40de-944b-e07fc1f90ae2";
    scan2.previewImageName = "thumbnail.jpg";
    scan2.imageRotation = 0;
    scan2.analysis.detectedStems = 38;
    scan2.analysis.detectedArea = 5.4;
    scan2.analysis.estimatedVolume = 16.2;
    scan2.analysis.aiConfidence = 0.91;
    scan2.analysis.analysisDate = scan2.createdAt;
    scan2.analysis.correctedStems = -1;
    scan2.analysis.correctedArea = -1.0;
    scan2.analysis.correctedVolume = -1.0;
    scan2.analysis.lastEditedAt = QDateTime();
    
    // Demo Scan 3
    Scan scan3;
    scan3.id = "550e8400-e29b-41d4-a716-446655440003";
    scan3.scanName = "Nadelholz Depot Ost";
    scan3.createdAt = QDateTime::currentDateTime().addDays(-3);
    scan3.updatedAt = QDateTime();
    scan3.latitude = -999.0;
    scan3.longitude = -999.0;
    scan3.processedImageID = "7c9e6679-7425-40de-944b-e07fc1f90ae3";
    scan3.previewImageName = "thumbnail.jpg";
    scan3.imageRotation = 0;
    scan3.analysis.detectedStems = 56;
    scan3.analysis.detectedArea = 8.3;
    scan3.analysis.estimatedVolume = 24.8;
    scan3.analysis.aiConfidence = 0.96;
    scan3.analysis.analysisDate = scan3.createdAt;
    scan3.analysis.correctedStems = -1;
    scan3.analysis.correctedArea = -1.0;
    scan3.analysis.correctedVolume = -1.0;
    scan3.analysis.lastEditedAt = QDateTime();
    
    // Demo Scan 4
    Scan scan4;
    scan4.id = "550e8400-e29b-41d4-a716-446655440004";
    scan4.scanName = "Laubholz Polter Nord";
    scan4.createdAt = QDateTime::currentDateTime().addDays(-4);
    scan4.updatedAt = QDateTime();
    scan4.latitude = -999.0;
    scan4.longitude = -999.0;
    scan4.processedImageID = "7c9e6679-7425-40de-944b-e07fc1f90ae4";
    scan4.previewImageName = "thumbnail.jpg";
    scan4.imageRotation = 0;
    scan4.analysis.detectedStems = 31;
    scan4.analysis.detectedArea = 4.5;
    scan4.analysis.estimatedVolume = 13.5;
    scan4.analysis.aiConfidence = 0.89;
    scan4.analysis.analysisDate = scan4.createdAt;
    scan4.analysis.correctedStems = -1;
    scan4.analysis.correctedArea = -1.0;
    scan4.analysis.correctedVolume = -1.0;
    scan4.analysis.lastEditedAt = QDateTime();
    
    // Demo Scan 5
    Scan scan5;
    scan5.id = "550e8400-e29b-41d4-a716-446655440005";
    scan5.scanName = "Fichte Waldrand Süd";
    scan5.createdAt = QDateTime::currentDateTime().addDays(-5);
    scan5.updatedAt = QDateTime();
    scan5.latitude = -999.0;
    scan5.longitude = -999.0;
    scan5.processedImageID = "7c9e6679-7425-40de-944b-e07fc1f90ae5";
    scan5.previewImageName = "thumbnail.jpg";
    scan5.imageRotation = 0;
    scan5.analysis.detectedStems = 47;
    scan5.analysis.detectedArea = 6.7;
    scan5.analysis.estimatedVolume = 20.1;
    scan5.analysis.aiConfidence = 0.93;
    scan5.analysis.analysisDate = scan5.createdAt;
    scan5.analysis.correctedStems = -1;
    scan5.analysis.correctedArea = -1.0;
    scan5.analysis.correctedVolume = -1.0;
    scan5.analysis.lastEditedAt = QDateTime();
    
    allScans << scan1 << scan2 << scan3 << scan4 << scan5;
}

void HistoryWidget::loadHistory() {
    // Load from storage
    allScans = ScanStorageManager::instance()->loadAllScans();
    
    qDebug() << "[HistoryWidget] Loaded" << allScans.size() << "scans from storage";
    
    filterScans();
}

void HistoryWidget::addScan(const Scan& scan) {
    allScans.prepend(scan); // Add to beginning
    filterScans();
}

void HistoryWidget::onSearchTextChanged(const QString& text) {
    filterScans();
}

void HistoryWidget::onFilterChanged(int index) {
    filterScans();
}

void HistoryWidget::filterScans() {
    scanTable->setRowCount(0);
    filteredScans.clear();
    
    QString searchText = searchBox->text().toLower().trimmed();
    QDateTime now = QDateTime::currentDateTime();
    
    for (const Scan& scan : allScans) {
        // Apply date filter (FIXED: correct day calculation)
        bool dateMatch = true;
        qint64 daysDiff = scan.createdAt.daysTo(now);
        
        switch (filterCombo->currentIndex()) {
            case 1: // Heute
                dateMatch = scan.createdAt.date() == now.date();
                break;
            case 2: // Letzte 7 Tage
                dateMatch = (daysDiff >= 0 && daysDiff <= 7);
                break;
            case 3: // Letzte 30 Tage
                dateMatch = (daysDiff >= 0 && daysDiff <= 30);
                break;
            default: // Alle
                dateMatch = true;
        }
        
        // Apply fuzzy search filter
        bool searchMatch = true;
        if (!searchText.isEmpty()) {
            searchMatch = fuzzyMatch(searchText, scan);
        }
        
        if (dateMatch && searchMatch) {
            filteredScans.append(scan);
        }
    }
    
    qDebug() << "[HistoryWidget] Filtered to" << filteredScans.size() << "scans";
    
    // Reset to first page and display
    currentPage = 0;
    loadPage(currentPage);
}

bool HistoryWidget::fuzzyMatch(const QString& searchText, const Scan& scan) const {
    // Convert search text to lowercase for case-insensitive matching
    QString search = searchText.toLower();
    
    // Searchable fields
    QString scanName = scan.scanName.toLower();
    QString scanId = scan.id.toLower();
    QString timestamp = scan.createdAt.toString("dd.MM.yyyy HH:mm").toLower();
    QString shortDate = scan.createdAt.toString("ddMMyyyy").toLower();
    QString dateWords = scan.createdAt.toString("dd MM yyyy HH mm").toLower();
    
    // Exact substring match (highest priority)
    if (scanName.contains(search) || 
        scanId.contains(search) || 
        timestamp.contains(search) ||
        shortDate.contains(search)) {
        return true;
    }
    
    // Fuzzy word matching - split search into words
    QStringList searchWords = search.split(QRegExp("\\s+"), Qt::SkipEmptyParts);
    
    if (searchWords.isEmpty()) {
        return false;
    }
    
    // Check if all search words are found (in any order)
    int matchedWords = 0;
    for (const QString& word : searchWords) {
        if (word.length() < 2) continue; // Skip single characters
        
        bool wordFound = scanName.contains(word) || 
                        scanId.contains(word) || 
                        dateWords.contains(word);
        
        if (wordFound) {
            matchedWords++;
        }
    }
    
    // Return true if at least 70% of words matched
    double matchRatio = static_cast<double>(matchedWords) / searchWords.size();
    return matchRatio >= 0.7;
}

void HistoryWidget::addRowToTable(const Scan& scan, int row) {
    // Scan Name
    QTableWidgetItem* nameItem = new QTableWidgetItem(scan.scanName);
    nameItem->setData(Qt::UserRole, scan.id); // Store ID for retrieval
    scanTable->setItem(row, 0, nameItem);
    
    // Location
    QString locationText = scan.location.isEmpty() ? "-" : scan.location;
    QTableWidgetItem* locationItem = new QTableWidgetItem(locationText);
    locationItem->setForeground(scan.location.isEmpty() ? QBrush(QColor("#666666")) : QBrush(QColor("#FFFFFF")));
    scanTable->setItem(row, 1, locationItem);
    
    // Stämme (use corrected if available, otherwise detected)
    int stemCount = (scan.analysis.correctedStems >= 0) ? scan.analysis.correctedStems : scan.analysis.detectedStems;
    QTableWidgetItem* stemsItem = new QTableWidgetItem(QString::number(stemCount));
    stemsItem->setTextAlignment(Qt::AlignCenter);
    scanTable->setItem(row, 2, stemsItem);
    
    // Genauigkeit (AI Confidence)
    QString accuracyText = "-";
    if (scan.analysis.aiConfidence >= 0) {
        accuracyText = QString::number(scan.analysis.aiConfidence * 100, 'f', 0) + "%";
    }
    QTableWidgetItem* accuracyItem = new QTableWidgetItem(accuracyText);
    accuracyItem->setTextAlignment(Qt::AlignCenter);
    if (scan.analysis.aiConfidence >= 0.8) {
        accuracyItem->setForeground(QBrush(QColor("#4CAF50"))); // Green for high accuracy
    } else if (scan.analysis.aiConfidence >= 0.6) {
        accuracyItem->setForeground(QBrush(QColor("#FFC107"))); // Yellow for medium accuracy
    } else if (scan.analysis.aiConfidence >= 0) {
        accuracyItem->setForeground(QBrush(QColor("#F44336"))); // Red for low accuracy
    }
    scanTable->setItem(row, 3, accuracyItem);
    
    // ID (shortened for display)
    QString shortId = scan.id.length() > 8 ? scan.id.left(8) + "..." : scan.id;
    QTableWidgetItem* idItem = new QTableWidgetItem(shortId);
    idItem->setForeground(QBrush(QColor("#A0A0A0")));
    idItem->setToolTip(scan.id); // Full ID in tooltip
    scanTable->setItem(row, 4, idItem);
    
    // Zeitpunkt
    QString timestamp = scan.createdAt.toString("dd.MM.yyyy HH:mm");
    QTableWidgetItem* timeItem = new QTableWidgetItem(timestamp);
    scanTable->setItem(row, 5, timeItem);
}

void HistoryWidget::onScanRowClicked(int row, int column) {
    if (row < 0 || row >= filteredScans.size()) {
        return;
    }
    
    showScanDetail(filteredScans[row]);
}

void HistoryWidget::showScanDetail(const Scan& scan) {
    detailView->showScan(scan);
    viewStack->setCurrentWidget(detailView);
}

void HistoryWidget::onBackFromDetail() {
    viewStack->setCurrentWidget(listView);
}

void HistoryWidget::onDeleteScan(const QString& scanId) {
    // Delete from storage and database
    ScanStorageManager::instance()->deleteScan(scanId);
    DatabaseManager::instance()->deleteScan(scanId);
    
    // Remove from lists
    for (int i = 0; i < allScans.size(); ++i) {
        if (allScans[i].id == scanId) {
            allScans.removeAt(i);
            break;
        }
    }
    
    filterScans();
    viewStack->setCurrentWidget(listView);
    
    QMessageBox::information(this, "Gelöscht", "Scan wurde erfolgreich gelöscht.");
}

void HistoryWidget::goToFirstPage() {
    currentPage = 0;
    loadPage(currentPage);
}

void HistoryWidget::goToPreviousPage() {
    if (currentPage > 0) {
        currentPage--;
        loadPage(currentPage);
    }
}

void HistoryWidget::goToNextPage() {
    if (currentPage < totalPages - 1) {
        currentPage++;
        loadPage(currentPage);
    }
}

void HistoryWidget::goToLastPage() {
    currentPage = totalPages - 1;
    if (currentPage < 0) currentPage = 0;
    loadPage(currentPage);
}

void HistoryWidget::loadPage(int page) {
    scanTable->setRowCount(0);
    
    int start = page * itemsPerPage;
    int end = qMin(start + itemsPerPage, filteredScans.size());
    
    for (int i = start; i < end; i++) {
        int row = scanTable->rowCount();
        scanTable->insertRow(row);
        addRowToTable(filteredScans[i], row);
    }
    
    updatePaginationControls();
}

void HistoryWidget::updatePaginationControls() {
    totalPages = (filteredScans.size() + itemsPerPage - 1) / itemsPerPage;
    if (totalPages == 0) totalPages = 1;
    
    int start = currentPage * itemsPerPage + 1;
    int end = qMin((currentPage + 1) * itemsPerPage, filteredScans.size());
    
    pageInfoLabel->setText(QString("Seite %1 von %2 (%3-%4 von %5 Einträgen)")
        .arg(currentPage + 1)
        .arg(totalPages)
        .arg(start)
        .arg(end)
        .arg(filteredScans.size()));
    
    firstPageBtn->setEnabled(currentPage > 0);
    prevPageBtn->setEnabled(currentPage > 0);
    nextPageBtn->setEnabled(currentPage < totalPages - 1);
    lastPageBtn->setEnabled(currentPage < totalPages - 1);
}
