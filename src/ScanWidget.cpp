#include "ScanWidget.h"
#include "MainWindow.h"
#include "NotificationWidget.h"
#include "ScanDataStructure.h"
#include "IconProvider.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QStandardPaths>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <QDateTime>
#include <QDir>
#include <QTimer>
#include <QDialog>
#include <QScrollArea>
#include <QEvent>
#include <QMouseEvent>
#include <QtConcurrent/QtConcurrent>
#include <QFuture>
#include <QMetaObject>
#include <QUuid>
#include <QInputDialog>
#include <QCheckBox>

// FileDragDropArea implementation
FileDragDropArea::FileDragDropArea(QWidget *parent)
    : QLabel(parent)
{
    setObjectName("fileDragDropArea");
    setAlignment(Qt::AlignCenter);
    setMinimumHeight(200);
    setAcceptDrops(true);
    setText("Bilder hier ablegen\noder klicken zum Auswählen");
}

void FileDragDropArea::dragEnterEvent(QDragEnterEvent *event) {
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
        setProperty("dragging", true);
        style()->unpolish(this);
        style()->polish(this);
    }
}

void FileDragDropArea::dragLeaveEvent(QDragLeaveEvent *event) {
    setProperty("dragging", false);
    style()->unpolish(this);
    style()->polish(this);
}

void FileDragDropArea::dropEvent(QDropEvent *event) {
    setProperty("dragging", false);
    style()->unpolish(this);
    style()->polish(this);
    
    const QMimeData *mimeData = event->mimeData();
    if (mimeData->hasUrls()) {
        emit filesDropped(mimeData->urls());
        event->acceptProposedAction();
    }
}

void FileDragDropArea::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        emit clicked();
    }
    QLabel::mousePressEvent(event);
}

// FileListItemWidget implementation
FileListItemWidget::FileListItemWidget(const QFileInfo& fileInfo, QWidget *parent)
    : QWidget(parent)
    , filePath(fileInfo.absoluteFilePath())
{
    setObjectName("fileItemWidget");
    setupUI(fileInfo);
}

void FileListItemWidget::setupUI(const QFileInfo& fileInfo) {
    QHBoxLayout* layout = new QHBoxLayout(this);
    layout->setContentsMargins(12, 8, 12, 8);
    
    // Preview thumbnail (clickable)
    QPushButton* previewButton = new QPushButton(this);
    previewButton->setObjectName("previewLabel");
    previewButton->setFixedSize(48, 48);
    previewButton->setCursor(Qt::PointingHandCursor);
    previewButton->setFlat(true);
    previewButton->setStyleSheet("QPushButton { border: none; background: transparent; }");
    QPixmap preview(fileInfo.absoluteFilePath());
    if (!preview.isNull()) {
        QIcon icon(preview.scaled(48, 48, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        previewButton->setIcon(icon);
        previewButton->setIconSize(QSize(48, 48));
    }
    connect(previewButton, &QPushButton::clicked, this, &FileListItemWidget::showImagePreview);
    layout->addWidget(previewButton);
    
    // File info
    QVBoxLayout* infoLayout = new QVBoxLayout();
    QLabel* fileNameLabel = new QLabel(fileInfo.fileName(), this);
    fileNameLabel->setObjectName("fileNameLabel");
    
    QString sizeStr;
    qint64 size = fileInfo.size();
    if (size < 1024) {
        sizeStr = QString::number(size) + " B";
    } else if (size < 1024 * 1024) {
        sizeStr = QString::number(size / 1024.0, 'f', 1) + " KB";
    } else {
        sizeStr = QString::number(size / (1024.0 * 1024.0), 'f', 1) + " MB";
    }
    
    QLabel* fileMetaLabel = new QLabel(sizeStr, this);
    fileMetaLabel->setObjectName("fileMetaLabel");
    
    infoLayout->addWidget(fileNameLabel);
    infoLayout->addWidget(fileMetaLabel);
    layout->addLayout(infoLayout, 1);
    
    // Remove button
    QPushButton* removeBtn = new QPushButton("Entfernen", this);
    removeBtn->setObjectName("subtleButton");
    removeBtn->setFixedHeight(32);
    connect(removeBtn, &QPushButton::clicked, [this]() {
        QListWidget* listWidget = qobject_cast<QListWidget*>(parentWidget()->parentWidget());
        if (listWidget) {
            for (int i = 0; i < listWidget->count(); ++i) {
                QListWidgetItem* item = listWidget->item(i);
                if (listWidget->itemWidget(item) == this) {
                    emit removeClicked(item);
                    break;
                }
            }
        }
    });
    layout->addWidget(removeBtn);
    
    setLayout(layout);
}

void FileListItemWidget::showImagePreview() {
    // Create a dialog to show the full image
    QDialog* dialog = new QDialog(this->window());
    dialog->setWindowTitle("Bildvorschau");
    dialog->setModal(true);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    
    QVBoxLayout* layout = new QVBoxLayout(dialog);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(16);
    
    // Create a scroll area for the image
    QScrollArea* scrollArea = new QScrollArea(dialog);
    scrollArea->setWidgetResizable(false);
    scrollArea->setAlignment(Qt::AlignCenter);
    scrollArea->setStyleSheet("QScrollArea { border: none; background-color: transparent; }");
    
    // Load and display the image
    QLabel* imageLabel = new QLabel(scrollArea);
    imageLabel->setAlignment(Qt::AlignCenter);
    QPixmap image(filePath);
    if (!image.isNull()) {
        // Scale image if too large, but maintain aspect ratio
        QSize maxSize(1200, 900);
        if (image.width() > maxSize.width() || image.height() > maxSize.height()) {
            image = image.scaled(maxSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        }
        imageLabel->setPixmap(image);
    } else {
        imageLabel->setText("Bild konnte nicht geladen werden");
        imageLabel->setStyleSheet("font-size: 16px; color: #A0A0A0;");
    }
    
    scrollArea->setWidget(imageLabel);
    layout->addWidget(scrollArea);
    
    // Add close button
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    QPushButton* closeBtn = new QPushButton("Schließen", dialog);
    closeBtn->setMinimumWidth(120);
    connect(closeBtn, &QPushButton::clicked, dialog, &QDialog::accept);
    buttonLayout->addWidget(closeBtn);
    buttonLayout->addStretch();
    layout->addLayout(buttonLayout);
    
    dialog->setLayout(layout);
    dialog->resize(900, 700);
    dialog->exec();
}

// CameraCaptureWidget implementation
CameraCaptureWidget::CameraCaptureWidget(CameraManager* camera, QWidget *parent)
    : QWidget(parent)
    , cameraManager(camera)
    , cameraActive(false)
    , captureCount(0)
{
    setupUI();
}

CameraCaptureWidget::~CameraCaptureWidget() {
    stopCamera();
}

void CameraCaptureWidget::setupUI() {
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    
    // Create a scroll area for the entire content
    QScrollArea* scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea->setStyleSheet("QScrollArea { background-color: transparent; border: none; }");
    
    QWidget* contentWidget = new QWidget();
    QVBoxLayout* contentLayout = new QVBoxLayout(contentWidget);
    contentLayout->setContentsMargins(40, 30, 40, 30);
    contentLayout->setSpacing(24);
    
    // Compact header
    QLabel* titleLabel = new QLabel("📷 Live Kamera", this);
    titleLabel->setStyleSheet("font-size: 24px; font-weight: 700; color: #FFFFFF;");
    contentLayout->addWidget(titleLabel);
    
    // Main camera card with better design
    QFrame* cameraCard = new QFrame(contentWidget);
    cameraCard->setObjectName("cameraCard");
    cameraCard->setStyleSheet(
        "QFrame#cameraCard { "
        "  background-color: #1A1A1A; "
        "  border: 1px solid #2A2A2A; "
        "  border-radius: 12px; "
        "}"
    );
    
    QVBoxLayout* cameraCardLayout = new QVBoxLayout(cameraCard);
    cameraCardLayout->setContentsMargins(20, 20, 20, 20);
    cameraCardLayout->setSpacing(16);
    
    // Camera view
    cameraViewLabel = new QLabel(cameraCard);
    cameraViewLabel->setFixedSize(880, 660); // 4:3 ratio
    cameraViewLabel->setScaledContents(false);
    cameraViewLabel->setAlignment(Qt::AlignCenter);
    cameraViewLabel->setStyleSheet(
        "QLabel { "
        "  background-color: #0D0D0D; "
        "  border: 1px solid #333333; "
        "  border-radius: 8px; "
        "  color: #666666; "
        "  font-size: 15px; "
        "}"
    );
    cameraViewLabel->setText("🎥 Kamera wird initialisiert...");
    cameraCardLayout->addWidget(cameraViewLabel, 0, Qt::AlignCenter);
    
    // Status label
    statusLabel = new QLabel("", cameraCard);
    statusLabel->setAlignment(Qt::AlignCenter);
    statusLabel->setStyleSheet(
        "font-size: 13px; "
        "color: #B1C80A; "
        "background-color: rgba(177, 200, 10, 0.08); "
        "padding: 8px 16px; "
        "border-radius: 6px;"
    );
    statusLabel->setVisible(false);
    cameraCardLayout->addWidget(statusLabel);
    
    // Capture button
    captureButton = new QPushButton("  Foto aufnehmen", cameraCard);
    captureButton->setIcon(QIcon(IconProvider::getCameraIcon(24)));
    captureButton->setIconSize(QSize(24, 24));
    captureButton->setMinimumHeight(52);
    captureButton->setMaximumWidth(220);
    captureButton->setEnabled(false);
    captureButton->setStyleSheet(
        "QPushButton { "
        "  background-color: #B1C80A; "
        "  color: #000000; "
        "  font-size: 15px; "
        "  font-weight: 700; "
        "  border-radius: 10px; "
        "  border: none; "
        "  padding: 0px 20px; "
        "}"
        "QPushButton:hover { "
        "  background-color: #C8E00F; "
        "}"
        "QPushButton:pressed { "
        "  background-color: #9AB009; "
        "}"
        "QPushButton:disabled { "
        "  background-color: #2A2A2A; "
        "  color: #666666; "
        "}"
    );
    connect(captureButton, &QPushButton::clicked, this, &CameraCaptureWidget::capturePhoto);
    
    QHBoxLayout* buttonCenterLayout = new QHBoxLayout();
    buttonCenterLayout->addStretch();
    buttonCenterLayout->addWidget(captureButton);
    buttonCenterLayout->addStretch();
    cameraCardLayout->addLayout(buttonCenterLayout);
    
    contentLayout->addWidget(cameraCard);
    
    // Thumbnails section
    QLabel* thumbLabel = new QLabel("📸 Aufgenommene Fotos", contentWidget);
    thumbLabel->setStyleSheet("font-size: 16px; font-weight: 600; color: #FFFFFF; margin-top: 8px;");
    contentLayout->addWidget(thumbLabel);
    
    // Thumbnail container
    QScrollArea* thumbScrollArea = new QScrollArea(contentWidget);
    thumbScrollArea->setWidgetResizable(true);
    thumbScrollArea->setFixedHeight(90);
    thumbScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    thumbScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    thumbScrollArea->setStyleSheet(
        "QScrollArea { "
        "  background-color: #1A1A1A; "
        "  border: 1px solid #2A2A2A; "
        "  border-radius: 8px; "
        "}"
        "QScrollBar:horizontal { "
        "  height: 5px; "
        "  background: transparent; "
        "}"
        "QScrollBar::handle:horizontal { "
        "  background: #B1C80A; "
        "  border-radius: 2px; "
        "  min-width: 30px; "
        "}"
    );
    
    thumbnailContainer = new QWidget();
    thumbnailContainer->setStyleSheet("background-color: transparent;");
    thumbnailLayout = new QHBoxLayout(thumbnailContainer);
    thumbnailLayout->setContentsMargins(6, 6, 6, 6);
    thumbnailLayout->setSpacing(8);
    thumbnailLayout->addStretch();
    
    thumbScrollArea->setWidget(thumbnailContainer);
    contentLayout->addWidget(thumbScrollArea);
    
    contentLayout->addStretch();
    
    scrollArea->setWidget(contentWidget);
    mainLayout->addWidget(scrollArea);
    
    // Frame timer
    frameTimer = new QTimer(this);
    connect(frameTimer, &QTimer::timeout, this, &CameraCaptureWidget::updateCameraFrame);
    
    // Start camera
    QTimer::singleShot(100, this, &CameraCaptureWidget::startCamera);
}

void CameraCaptureWidget::startCamera() {
    if (cameraActive) return;
    
    statusLabel->setText("Kamera wird geöffnet...");
    cameraViewLabel->setText("Verbinde mit Kamera...");
    
    // Try to find built-in camera (not iPhone/external)
    bool cameraFound = false;
    
    // Try camera indices 0, 1, 2 to find the right one
    for (int i = 0; i < 3; i++) {
        if (cameraManager && cameraManager->selectCamera(i)) {
            // Test if this is a valid camera by capturing a frame
            cv::Mat testFrame = cameraManager->captureFrame();
            if (!testFrame.empty() && testFrame.cols > 0 && testFrame.rows > 0) {
                cameraFound = true;
                qDebug() << "[Camera] Using camera index:" << i;
                break;
            }
            cameraManager->release();
        }
    }
    
    if (!cameraFound) {
        statusLabel->setText("❌ Fehler: Kamera konnte nicht geöffnet werden");
        cameraViewLabel->setText("Keine Kamera gefunden\n\nBitte überprüfen Sie:\n• Kamera-Berechtigungen\n• Kamera-Verbindung");
        captureButton->setEnabled(false);
        onCameraError("Kamera nicht verfügbar");
        return;
    }
    
    cameraActive = true;
    captureButton->setEnabled(true);
    statusLabel->setVisible(false); // Hide status label when camera is active
    frameTimer->start(33); // ~30 FPS
}

void CameraCaptureWidget::stopCamera() {
    if (!cameraActive) return;
    
    frameTimer->stop();
    if (cameraManager) {
        cameraManager->release();
    }
    cameraActive = false;
    captureButton->setEnabled(false);
}

void CameraCaptureWidget::updateCameraFrame() {
    if (!cameraActive || !cameraManager) return;
    
    cv::Mat frame = cameraManager->captureFrame();
    if (frame.empty()) {
        return;
    }
    
    // Convert to QImage and display
    cv::Mat rgb;
    cv::cvtColor(frame, rgb, cv::COLOR_BGR2RGB);
    
    QImage qimg(rgb.data, rgb.cols, rgb.rows, rgb.step, QImage::Format_RGB888);
    QPixmap pixmap = QPixmap::fromImage(qimg);
    
    // Scale to fit label while maintaining aspect ratio
    pixmap = pixmap.scaled(cameraViewLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
    cameraViewLabel->setPixmap(pixmap);
}

void CameraCaptureWidget::capturePhoto() {
    if (!cameraActive || !cameraManager) return;
    
    cv::Mat frame = cameraManager->capturePhoto();
    if (frame.empty()) {
        statusLabel->setText("❌ Fehler beim Aufnehmen");
        statusLabel->setVisible(true);
        QTimer::singleShot(3000, [this]() { statusLabel->setVisible(false); });
        return;
    }
    
    // Save the photo
    QString filePath = saveFrame(frame);
    if (!filePath.isEmpty()) {
        captureCount++;
        capturedPhotos.append(filePath);
        addThumbnail(filePath); // NEW: Add thumbnail
        emit photoCaptured(filePath);
        
        // Flash effect
        cameraViewLabel->setStyleSheet(
            "QLabel { background-color: #FFFFFF; border: 2px solid #B1C80A; border-radius: 12px; }"
        );
        QTimer::singleShot(100, [this]() {
            cameraViewLabel->setStyleSheet(
                "QLabel { background-color: #1E1E1E; border: 2px solid #3A3A3A; border-radius: 12px; }"
            );
        });
    } else {
        statusLabel->setText("❌ Fehler beim Speichern");
        statusLabel->setVisible(true);
        QTimer::singleShot(3000, [this]() { statusLabel->setVisible(false); });
    }
}

void CameraCaptureWidget::addThumbnail(const QString& filePath) {
    // Create clean thumbnail
    QFrame* thumbFrame = new QFrame(thumbnailContainer);
    thumbFrame->setFixedSize(70, 70);
    thumbFrame->setStyleSheet(
        "QFrame { "
        "  background-color: #0D0D0D; "
        "  border: 1px solid #333333; "
        "  border-radius: 6px; "
        "}"
    );
    
    QVBoxLayout* thumbLayout = new QVBoxLayout(thumbFrame);
    thumbLayout->setContentsMargins(2, 2, 2, 2);
    thumbLayout->setSpacing(1);
    
    // Thumbnail image
    QLabel* imgLabel = new QLabel(thumbFrame);
    QPixmap pixmap(filePath);
    if (!pixmap.isNull()) {
        imgLabel->setPixmap(pixmap.scaled(66, 50, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
    imgLabel->setAlignment(Qt::AlignCenter);
    thumbLayout->addWidget(imgLabel);
    
    // Remove button
    QPushButton* removeBtn = new QPushButton("×", thumbFrame);
    removeBtn->setFixedSize(16, 16);
    removeBtn->setStyleSheet(
        "QPushButton { "
        "  background-color: #DC3545; "
        "  color: white; "
        "  border: none; "
        "  border-radius: 8px; "
        "  font-size: 12px; "
        "  font-weight: bold; "
        "  padding: 0px; "
        "}"
        "QPushButton:hover { background-color: #C82333; }"
    );
    connect(removeBtn, &QPushButton::clicked, [this, filePath, thumbFrame]() {
        capturedPhotos.removeAll(filePath);
        thumbFrame->deleteLater();
        QFile::remove(filePath);
    });
    thumbLayout->addWidget(removeBtn, 0, Qt::AlignCenter);
    
    // Insert before the stretch
    thumbnailLayout->insertWidget(thumbnailLayout->count() - 1, thumbFrame);
}

void CameraCaptureWidget::clearCapturedPhotos() {
    capturedPhotos.clear();
    captureCount = 0;
    
    // Remove all thumbnail widgets
    while (thumbnailLayout->count() > 1) { // Keep the stretch
        QLayoutItem* item = thumbnailLayout->takeAt(0);
        if (item->widget()) {
            item->widget()->deleteLater();
        }
        delete item;
    }
}

QString CameraCaptureWidget::saveFrame(const cv::Mat& frame) {
    QString tempDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    QString fileName = QString("camera_capture_%1_%2.jpg")
        .arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss"))
        .arg(QUuid::createUuid().toString().mid(1, 8));
    QString filePath = tempDir + "/" + fileName;
    
    if (cameraManager->savePhoto(frame, filePath.toStdString())) {
        return filePath;
    }
    return QString();
}

void CameraCaptureWidget::onCameraError(const QString& error) {
    qWarning() << "[Camera] Error:" << error;
    statusLabel->setText("❌ " + error);
    statusLabel->setVisible(true);
    captureButton->setEnabled(false);
}

// ChoosePicturesWidget implementation
ChoosePicturesWidget::ChoosePicturesWidget(CameraManager* camera, QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    
    // Create camera tab
    cameraTab = new CameraCaptureWidget(camera, this);
    tabWidget->addTab(cameraTab, "📷 Kamera");
    
    // Connect camera capture signal
    connect(cameraTab, &CameraCaptureWidget::photoCaptured, 
            this, &ChoosePicturesWidget::onPhotoCaptured);
}

void ChoosePicturesWidget::setupUI() {
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(48, 48, 48, 48);
    mainLayout->setSpacing(20);
    
    // Header section
    QVBoxLayout* headerLayout = new QVBoxLayout();
    headerLayout->setSpacing(8);
    
    QLabel* titleLabel = new QLabel("Neuer Scan", this);
    titleLabel->setObjectName("titleLabel");
    headerLayout->addWidget(titleLabel);
    
    QLabel* subtitleLabel = new QLabel("Schritt 1: Bilder auswählen oder aufnehmen", this);
    subtitleLabel->setObjectName("sectionHeader");
    subtitleLabel->setStyleSheet("font-size: 16px; font-weight: 500; padding-top: 0px;");
    headerLayout->addWidget(subtitleLabel);
    
    mainLayout->addLayout(headerLayout);
    mainLayout->addSpacing(10);
    
    // Tab widget for file picker and camera
    tabWidget = new QTabWidget(this);
    tabWidget->setMinimumHeight(500);
    
    // Tab 1: File Picker
    filePickerTab = new QWidget(this);
    QVBoxLayout* filePickerLayout = new QVBoxLayout(filePickerTab);
    filePickerLayout->setContentsMargins(20, 20, 20, 20);
    filePickerLayout->setSpacing(20);
    
    FileDragDropArea* dragDropArea = new FileDragDropArea(filePickerTab);
    connect(dragDropArea, &FileDragDropArea::filesDropped, this, &ChoosePicturesWidget::onFilesDropped);
    connect(dragDropArea, &FileDragDropArea::clicked, this, &ChoosePicturesWidget::onAddPhotos);
    dragDropArea->setCursor(Qt::PointingHandCursor);
    filePickerLayout->addWidget(dragDropArea);
    
    QPushButton* addButton = new QPushButton(" Bilder hinzufügen", filePickerTab);
    addButton->setIcon(QIcon(IconProvider::getFileIcon(24)));
    addButton->setIconSize(QSize(24, 24));
    addButton->setObjectName("subtleButton");
    addButton->setMinimumHeight(50);
    connect(addButton, &QPushButton::clicked, this, &ChoosePicturesWidget::onAddPhotos);
    
    QHBoxLayout* addButtonLayout = new QHBoxLayout();
    addButtonLayout->addStretch();
    addButton->setMinimumWidth(200);
    addButtonLayout->addWidget(addButton);
    addButtonLayout->addStretch();
    filePickerLayout->addLayout(addButtonLayout);
    
    filePickerLayout->addStretch();
    tabWidget->addTab(filePickerTab, "📁 Bilder auswählen");
    
    // Camera tab will be added in constructor
    mainLayout->addWidget(tabWidget);
    
    // Photo list (shared between both tabs) - only shown when images are selected
    selectedLabel = new QLabel("Ausgewählte Bilder:", this);
    selectedLabel->setObjectName("sectionHeader");
    selectedLabel->setStyleSheet("font-size: 16px; font-weight: 600; padding-top: 10px;");
    selectedLabel->setVisible(false); // Hidden by default
    mainLayout->addWidget(selectedLabel);
    
    photoList = new QListWidget(this);
    photoList->setObjectName("photoList");
    photoList->setSpacing(8);
    photoList->setMinimumHeight(200);
    photoList->setVisible(false); // Hidden by default
    mainLayout->addWidget(photoList);
    
    // NEW: Stitching checkbox
    stitchingCheckbox = new QCheckBox("Bilder zusammenfügen (Stitching)", this);
    stitchingCheckbox->setChecked(true); // Enabled by default
    stitchingCheckbox->setStyleSheet("font-size: 14px; padding: 10px;");
    stitchingCheckbox->setToolTip("Wenn deaktiviert, wird nur das erste Bild analysiert");
    mainLayout->addWidget(stitchingCheckbox);
    
    // Analyze button
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    
    analyzeButton = new QPushButton(" Analysieren", this);
    analyzeButton->setIcon(QIcon(IconProvider::getAnalyzeIcon(24)));
    analyzeButton->setIconSize(QSize(24, 24));
    analyzeButton->setEnabled(false);
    analyzeButton->setMinimumWidth(200);
    analyzeButton->setMinimumHeight(50);
    connect(analyzeButton, &QPushButton::clicked, this, &ChoosePicturesWidget::nextStep);
    buttonLayout->addWidget(analyzeButton);
    buttonLayout->addStretch();
    
    mainLayout->addLayout(buttonLayout);
    setLayout(mainLayout);
}

void ChoosePicturesWidget::onAddPhotos() {
    QStringList files = QFileDialog::getOpenFileNames(
        this,
        "Bilder auswählen",
        QStandardPaths::writableLocation(QStandardPaths::PicturesLocation),
        "Bilder (*.png *.jpg *.jpeg *.bmp)"
    );
    
    if (!files.isEmpty()) {
        addFiles(files);
    }
}

void ChoosePicturesWidget::onFilesDropped(const QList<QUrl>& urls) {
    QStringList files;
    QStringList invalidFiles;
    int invalidCount = 0;
    
    for (const QUrl& url : urls) {
        if (url.isLocalFile()) {
            QString filePath = url.toLocalFile();
            QFileInfo fileInfo(filePath);
            
            if (fileInfo.isFile()) {
                QString suffix = fileInfo.suffix().toLower();
                if (suffix == "png" || suffix == "jpg" || suffix == "jpeg" || suffix == "bmp") {
                    files.append(filePath);
                } else {
                    invalidFiles.append(fileInfo.fileName());
                    invalidCount++;
                }
            }
        }
    }
    
    // Show error notification for invalid files
    if (invalidCount > 0) {
        MainWindow* mainWindow = qobject_cast<MainWindow*>(window());
        if (mainWindow) {
            QString message;
            if (invalidCount == 1) {
                message = QString("Ungültiges Dateiformat: %1\nNur PNG, JPG, JPEG und BMP werden unterstützt.")
                    .arg(invalidFiles.first());
            } else {
                message = QString("%1 Dateien haben ein ungültiges Format.\nNur PNG, JPG, JPEG und BMP werden unterstützt.")
                    .arg(invalidCount);
            }
            mainWindow->showNotification(message, NotificationType::Error);
        }
    }
    
    if (!files.isEmpty()) {
        addFiles(files);
    }
}

void ChoosePicturesWidget::addFiles(const QStringList& files) {
    for (const QString& file : files) {
        // Avoid duplicates
        if (selectedFiles.contains(file)) {
            continue;
        }
        
        selectedFiles.append(file);
        QFileInfo fileInfo(file);
        QListWidgetItem* item = new QListWidgetItem(photoList);
        item->setData(Qt::UserRole, file); // Store file path in item
        FileListItemWidget* itemWidget = new FileListItemWidget(fileInfo, photoList);
        connect(itemWidget, &FileListItemWidget::removeClicked, this, &ChoosePicturesWidget::onRemovePhoto);
        item->setSizeHint(itemWidget->sizeHint());
        photoList->addItem(item);
        photoList->setItemWidget(item, itemWidget);
    }
    updateNextButtonState();
}

void ChoosePicturesWidget::onRemovePhoto(QListWidgetItem* item) {
    QString filePath = item->data(Qt::UserRole).toString();
    selectedFiles.removeOne(filePath);
    delete item;
    updateNextButtonState();
}

void ChoosePicturesWidget::onPhotoCaptured(const QString& filePath) {
    qDebug() << "[Camera] Photo captured:" << filePath;
    
    // Add captured photo to the list
    addFiles(QStringList() << filePath);
}

bool ChoosePicturesWidget::shouldStitchImages() const {
    return stitchingCheckbox->isChecked();
}

void ChoosePicturesWidget::updateNextButtonState() {
    bool hasImages = photoList->count() > 0;
    analyzeButton->setEnabled(hasImages);
    
    // Show/hide the photo list section based on whether images are selected
    selectedLabel->setVisible(hasImages);
    photoList->setVisible(hasImages);
    
    // Update analyze button text with count
    if (selectedFiles.isEmpty()) {
        analyzeButton->setText("Analysieren");
    } else {
        analyzeButton->setText(QString("Analysieren (%1 Bilder)").arg(selectedFiles.size()));
    }
}

QStringList ChoosePicturesWidget::getSelectedFiles() const {
    return selectedFiles;
}

void ChoosePicturesWidget::reset() {
    photoList->clear();
    selectedFiles.clear();
    updateNextButtonState();
}

// Step 2: StitchingWidget implementation
StitchingWidget::StitchingWidget(ImageStitcher* stitcher, QWidget *parent)
    : QWidget(parent)
    , imageStitcher(stitcher)
{
    setupUI();
}

void StitchingWidget::setupUI() {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(48, 48, 48, 48);
    layout->setSpacing(32);
    layout->setAlignment(Qt::AlignCenter);
    
    QLabel* titleLabel = new QLabel("Stitching läuft...", this);
    titleLabel->setObjectName("titleLabel");
    titleLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(titleLabel);
    
    QLabel* subtitleLabel = new QLabel("Schritt 2 von 5: Bilder werden zusammengefügt", this);
    subtitleLabel->setObjectName("sectionHeader");
    subtitleLabel->setStyleSheet("font-size: 15px; font-weight: 400; padding-top: 0px;");
    subtitleLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(subtitleLabel);
    
    layout->addSpacing(20);
    
    statusLabel = new QLabel("Bilder werden verarbeitet...", this);
    statusLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(statusLabel);
    
    progressBar = new QProgressBar(this);
    progressBar->setMinimum(0);
    progressBar->setMaximum(100);
    progressBar->setTextVisible(true);
    progressBar->setFixedHeight(32);
    progressBar->setFixedWidth(400);
    layout->addWidget(progressBar, 0, Qt::AlignCenter);
    
    setLayout(layout);
}

void StitchingWidget::startStitching(const QStringList& files) {
    if (files.isEmpty()) {
        emit stitchingFailed("Keine Bilder ausgewählt");
        return;
    }
    
    // Convert QStringList to std::vector<std::string>
    std::vector<std::string> filePaths;
    for (const QString& file : files) {
        filePaths.push_back(file.toStdString());
}

    // Run stitching in a separate thread
    QFuture<void> future = QtConcurrent::run([this, filePaths]() {
        cv::Mat stitchedImage;
        
        // Stitching with progress callback
        auto progressCallback = [this](float progress, const std::string& status) {
            QMetaObject::invokeMethod(this, [this, progress, status]() {
                int progressInt = static_cast<int>(progress * 100);
                progressBar->setValue(progressInt);
                statusLabel->setText(QString::fromStdString(status));
            }, Qt::QueuedConnection);
        };
        
        // Perform stitching
        ImageStitcher::StitchResult result = imageStitcher->stitchImagesFromPaths(
            filePaths, stitchedImage, progressCallback
        );
        
        // Check result
        if (result != ImageStitcher::StitchResult::SUCCESS) {
            QString errorMsg = QString::fromStdString(imageStitcher->getErrorMessage(result));
            QMetaObject::invokeMethod(this, [this, errorMsg]() {
                emit stitchingFailed(errorMsg);
            }, Qt::QueuedConnection);
            return;
        }
        
        // Emit success
        QMetaObject::invokeMethod(this, [this, stitchedImage]() {
            progressBar->setValue(100);
            statusLabel->setText("Stitching abgeschlossen!");
            emit stitchingComplete(stitchedImage);
        }, Qt::QueuedConnection);
    });
}

// Step 3: StitchedImageReviewWidget implementation
StitchedImageReviewWidget::StitchedImageReviewWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
}

void StitchedImageReviewWidget::setupUI() {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(48, 48, 48, 48);
    layout->setSpacing(24);
    
    // Header
    QVBoxLayout* headerLayout = new QVBoxLayout();
    headerLayout->setSpacing(8);
    
    QLabel* titleLabel = new QLabel("Stitching Ergebnis", this);
    titleLabel->setObjectName("titleLabel");
    headerLayout->addWidget(titleLabel);
    
    QLabel* subtitleLabel = new QLabel("Schritt 3 von 5: Prüfen Sie das zusammengefügte Bild", this);
    subtitleLabel->setObjectName("sectionHeader");
    subtitleLabel->setStyleSheet("font-size: 16px; font-weight: 500; padding-top: 0px;");
    headerLayout->addWidget(subtitleLabel);
    
    layout->addLayout(headerLayout);
    layout->addSpacing(10);
    
    // Image display
    imageLabel = new QLabel(this);
    imageLabel->setMinimumSize(800, 600);
    imageLabel->setScaledContents(false);
    imageLabel->setAlignment(Qt::AlignCenter);
    imageLabel->setStyleSheet("border: 1px solid #3A3A3A; border-radius: 8px;");
    layout->addWidget(imageLabel);
    
    // Buttons
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    
    QPushButton* retryBtn = new QPushButton("Erneut stitchen", this);
    retryBtn->setObjectName("subtleButton");
    connect(retryBtn, &QPushButton::clicked, this, &StitchedImageReviewWidget::retryStitching);
    buttonLayout->addWidget(retryBtn);
    
    QPushButton* proceedBtn = new QPushButton("Weiter zur Holzerkennung", this);
    connect(proceedBtn, &QPushButton::clicked, this, &StitchedImageReviewWidget::proceedToDetection);
    buttonLayout->addWidget(proceedBtn);
    
    layout->addLayout(buttonLayout);
    setLayout(layout);
}

void StitchedImageReviewWidget::showStitchedImage(const cv::Mat& image) {
    currentImage = image.clone();
    QImage qImage = cvMatToQImage(image);
    
    // Scale image to fit display
    QPixmap pixmap = QPixmap::fromImage(qImage);
    if (pixmap.width() > 800 || pixmap.height() > 600) {
        pixmap = pixmap.scaled(800, 600, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    imageLabel->setPixmap(pixmap);
}

QImage StitchedImageReviewWidget::cvMatToQImage(const cv::Mat& mat) {
    if (mat.empty()) {
        return QImage();
    }
    
    cv::Mat rgb;
    if (mat.channels() == 1) {
        cv::cvtColor(mat, rgb, cv::COLOR_GRAY2RGB);
    } else if (mat.channels() == 4) {
        cv::cvtColor(mat, rgb, cv::COLOR_BGRA2RGB);
    } else {
        cv::cvtColor(mat, rgb, cv::COLOR_BGR2RGB);
    }
    
    return QImage(rgb.data, rgb.cols, rgb.rows, rgb.step, QImage::Format_RGB888).copy();
    }

// Step 4: DetectionWidget implementation
DetectionWidget::DetectionWidget(WoodDetector* detector, QWidget *parent)
    : QWidget(parent)
    , woodDetector(detector)
{
    setupUI();
}

void DetectionWidget::setupUI() {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(48, 48, 48, 48);
    layout->setSpacing(32);
    layout->setAlignment(Qt::AlignCenter);
    
    QLabel* titleLabel = new QLabel("Holzerkennung läuft...", this);
    titleLabel->setObjectName("titleLabel");
    titleLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(titleLabel);
    
    QLabel* subtitleLabel = new QLabel("Schritt 4 von 5: Stämme werden gezählt", this);
    subtitleLabel->setObjectName("sectionHeader");
    subtitleLabel->setStyleSheet("font-size: 15px; font-weight: 400; padding-top: 0px;");
    subtitleLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(subtitleLabel);
    
    layout->addSpacing(20);
    
    statusLabel = new QLabel("Holzstämme werden erkannt...", this);
    statusLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(statusLabel);
    
    progressBar = new QProgressBar(this);
    progressBar->setMinimum(0);
    progressBar->setMaximum(100);
    progressBar->setTextVisible(true);
    progressBar->setFixedHeight(32);
    progressBar->setFixedWidth(400);
    layout->addWidget(progressBar, 0, Qt::AlignCenter);
    
    setLayout(layout);
}

void DetectionWidget::startDetection(const cv::Mat& stitchedImage) {
    if (stitchedImage.empty()) {
        emit detectionFailed("Kein Bild für die Erkennung vorhanden");
        return;
    }
    
    // Run detection in a separate thread
    QFuture<void> future = QtConcurrent::run([this, stitchedImage]() {
        // Update progress
        QMetaObject::invokeMethod(this, [this]() {
            progressBar->setValue(20);
            statusLabel->setText("Bildanalyse läuft...");
        }, Qt::QueuedConnection);
        
        // Perform wood detection
        WoodDetectionResult detectionResult = woodDetector->detectWood(stitchedImage);
        
        // Update progress
        QMetaObject::invokeMethod(this, [this]() {
            progressBar->setValue(80);
            statusLabel->setText("Stämme werden gezählt...");
        }, Qt::QueuedConnection);
        
        // Emit success
        QMetaObject::invokeMethod(this, [this, stitchedImage, detectionResult]() {
            progressBar->setValue(100);
            statusLabel->setText("Holzerkennung abgeschlossen!");
            emit detectionComplete(stitchedImage, detectionResult);
        }, Qt::QueuedConnection);
    });
}

// ReviewResultsWidget implementation
ReviewResultsWidget::ReviewResultsWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
}

void ReviewResultsWidget::setupUI() {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(48, 48, 48, 48);
    layout->setSpacing(24);
    
    // Header section
    QVBoxLayout* headerLayout = new QVBoxLayout();
    headerLayout->setSpacing(8);
    
    QLabel* titleLabel = new QLabel("Scan Ergebnisse", this);
    titleLabel->setObjectName("titleLabel");
    headerLayout->addWidget(titleLabel);
    
    QLabel* subtitleLabel = new QLabel("Schritt 5 von 5: Ergebnisse prüfen und speichern", this);
    subtitleLabel->setObjectName("sectionHeader");
    subtitleLabel->setStyleSheet("font-size: 16px; font-weight: 500; padding-top: 0px;");
    headerLayout->addWidget(subtitleLabel);
    
    layout->addLayout(headerLayout);
    layout->addSpacing(10);
    
    // Image display
    imageLabel = new QLabel(this);
    imageLabel->setMinimumSize(640, 480);
    imageLabel->setScaledContents(true);
    imageLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(imageLabel);
    
    // Results
    QHBoxLayout* resultsLayout = new QHBoxLayout();
    
    logCountLabel = new QLabel(this);
    logCountLabel->setObjectName("statValue");
    volumeLabel = new QLabel(this);
    volumeLabel->setObjectName("statValue");
    accuracyLabel = new QLabel(this);
    accuracyLabel->setObjectName("statValue");
    
    resultsLayout->addWidget(new QLabel("Stämme:", this));
    resultsLayout->addWidget(logCountLabel);
    resultsLayout->addStretch();
    resultsLayout->addWidget(new QLabel("Volumen:", this));
    resultsLayout->addWidget(volumeLabel);
    resultsLayout->addStretch();
    resultsLayout->addWidget(new QLabel("Genauigkeit:", this));
    resultsLayout->addWidget(accuracyLabel);
    
    layout->addLayout(resultsLayout);
    
    // Buttons
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    
    QPushButton* editBtn = new QPushButton("Bearbeiten", this);
    editBtn->setObjectName("subtleButton");
    connect(editBtn, &QPushButton::clicked, this, &ReviewResultsWidget::editClicked);
    buttonLayout->addWidget(editBtn);
    
    QPushButton* saveBtn = new QPushButton("Speichern", this);
    connect(saveBtn, &QPushButton::clicked, this, &ReviewResultsWidget::saveClicked);
    buttonLayout->addWidget(saveBtn);
    
    QPushButton* newScanBtn = new QPushButton("Neuer Scan", this);
    newScanBtn->setObjectName("subtleButton");
    connect(newScanBtn, &QPushButton::clicked, this, &ReviewResultsWidget::newScanClicked);
    buttonLayout->addWidget(newScanBtn);
    
    layout->addLayout(buttonLayout);
    setLayout(layout);
}

void ReviewResultsWidget::showResults(const cv::Mat& image, const WoodDetectionResult& result) {
    QImage qImage = cvMatToQImage(image);
    imageLabel->setPixmap(QPixmap::fromImage(qImage));
    
    // Compute log count from wood regions
    int logCount = result.woodRegions.size();
    
    // Estimate volume (simplified calculation: assume each region represents ~0.5 m³)
    double estimatedVolume = logCount * 0.5;
    
    logCountLabel->setText(QString::number(logCount));
    volumeLabel->setText(QString::number(estimatedVolume, 'f', 2) + " m³");
    accuracyLabel->setText(QString::number(result.confidence * 100, 'f', 1) + "%");
}

QImage ReviewResultsWidget::cvMatToQImage(const cv::Mat& mat) {
    if (mat.empty()) {
        return QImage();
    }
    
    cv::Mat rgb;
    if (mat.channels() == 1) {
        cv::cvtColor(mat, rgb, cv::COLOR_GRAY2RGB);
    } else if (mat.channels() == 4) {
        cv::cvtColor(mat, rgb, cv::COLOR_BGRA2RGB);
    } else {
        cv::cvtColor(mat, rgb, cv::COLOR_BGR2RGB);
        }
    
    return QImage(rgb.data, rgb.cols, rgb.rows, rgb.step, QImage::Format_RGB888).copy();
}

// EditResultsWidget implementation
EditResultsWidget::EditResultsWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
}

void EditResultsWidget::setupUI() {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(40, 40, 40, 40);
    
    QLabel* titleLabel = new QLabel("Ergebnisse bearbeiten", this);
    titleLabel->setObjectName("titleLabel");
    layout->addWidget(titleLabel);
    
    layout->addWidget(new QLabel("Bearbeitungsfunktion noch nicht implementiert", this));
    
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    
    QPushButton* cancelBtn = new QPushButton("Abbrechen", this);
    cancelBtn->setObjectName("subtleButton");
    connect(cancelBtn, &QPushButton::clicked, this, &EditResultsWidget::cancelEdits);
    buttonLayout->addWidget(cancelBtn);
    
    QPushButton* saveBtn = new QPushButton("Änderungen speichern", this);
    connect(saveBtn, &QPushButton::clicked, this, &EditResultsWidget::saveEdits);
    buttonLayout->addWidget(saveBtn);
    
    layout->addLayout(buttonLayout);
    layout->addStretch();
    setLayout(layout);
}

void EditResultsWidget::setImage(const cv::Mat& image, const WoodDetectionResult& result) {
    // Implementation for editing
}

// ScanWidget implementation
ScanWidget::ScanWidget(ImageStitcher* stitcher, WoodDetector* detector, QWidget *parent)
    : QWidget(parent)
    , cameraManager(new CameraManager())
    , imageStitcher(stitcher)
    , woodDetector(detector)
{
    setupUI();
}

void ScanWidget::setupUI() {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    
    stepsStack = new QStackedWidget(this);
    stepsStack->setObjectName("scanWidget");
    
    // Create all 5 steps
    step1 = new ChoosePicturesWidget(cameraManager, this);
    step2 = new StitchingWidget(imageStitcher, this);
    step3 = new StitchedImageReviewWidget(this);
    step4 = new DetectionWidget(woodDetector, this);
    step5 = new ReviewResultsWidget(this);
    
    stepsStack->addWidget(step1);
    stepsStack->addWidget(step2);
    stepsStack->addWidget(step3);
    stepsStack->addWidget(step4);
    stepsStack->addWidget(step5);
    
    layout->addWidget(stepsStack);
    setLayout(layout);
    
    // Connect signals for 5-step workflow
    connect(step1, &ChoosePicturesWidget::nextStep, this, &ScanWidget::goToStep2);
    connect(step2, &StitchingWidget::stitchingComplete, this, &ScanWidget::goToStep3);
    connect(step2, &StitchingWidget::stitchingFailed, this, &ScanWidget::handleStitchingError);
    connect(step3, &StitchedImageReviewWidget::proceedToDetection, this, &ScanWidget::goToStep4);
    connect(step3, &StitchedImageReviewWidget::retryStitching, this, &ScanWidget::retryStitching);
    connect(step4, &DetectionWidget::detectionComplete, this, &ScanWidget::goToStep5);
    connect(step4, &DetectionWidget::detectionFailed, this, &ScanWidget::handleDetectionError);
    connect(step5, &ReviewResultsWidget::saveClicked, this, &ScanWidget::saveScan);
    connect(step5, &ReviewResultsWidget::newScanClicked, this, &ScanWidget::startNewScan);
}

void ScanWidget::resetToStep1() {
    step1->reset();
    stepsStack->setCurrentWidget(step1);
}

void ScanWidget::goToStep2() {
    QStringList files = step1->getSelectedFiles();
    if (files.isEmpty()) {
        MainWindow* mainWindow = qobject_cast<MainWindow*>(window());
        if (mainWindow) {
            mainWindow->showNotification("Bitte wählen Sie mindestens ein Bild aus", NotificationType::Warning);
        }
        return;
    }
    
    // NEW: Check if stitching is enabled
    bool shouldStitch = step1->shouldStitchImages();
    
    // If stitching is disabled or only one image, skip stitching and go directly to detection
    if (!shouldStitch || files.size() == 1) {
        qDebug() << "[ScanWidget] Stitching disabled or single image - skipping to detection";
        
        // Load the first (or only) image
        cv::Mat image = cv::imread(files.first().toStdString());
        if (image.empty()) {
            MainWindow* mainWindow = qobject_cast<MainWindow*>(window());
            if (mainWindow) {
                mainWindow->showNotification("Fehler beim Laden des Bildes", NotificationType::Error);
            }
            return;
        }
        
        // Store as "stitched" image and go directly to step 4
        currentStitchedImage = image.clone();
        stepsStack->setCurrentWidget(step4);
        step4->startDetection(currentStitchedImage);
        return;
    }
    
    // Otherwise, proceed with stitching
    stepsStack->setCurrentWidget(step2);
    step2->startStitching(files);
}

void ScanWidget::goToStep3(const cv::Mat& stitchedImage) {
    currentStitchedImage = stitchedImage.clone();
    
    step3->showStitchedImage(stitchedImage);
    stepsStack->setCurrentWidget(step3);
}

void ScanWidget::goToStep4() {
    stepsStack->setCurrentWidget(step4);
    step4->startDetection(currentStitchedImage);
}

void ScanWidget::goToStep5(const cv::Mat& image, const WoodDetectionResult& result) {
    currentStitchedImage = image.clone();
    currentDetectionResult = result;
    
    step5->showResults(image, result);
    stepsStack->setCurrentWidget(step5);
}

void ScanWidget::handleStitchingError(const QString& error) {
    MainWindow* mainWindow = qobject_cast<MainWindow*>(window());
    if (mainWindow) {
        mainWindow->showNotification("Stitching fehlgeschlagen: " + error, NotificationType::Error);
        }
    resetToStep1();
}

void ScanWidget::handleDetectionError(const QString& error) {
    MainWindow* mainWindow = qobject_cast<MainWindow*>(window());
    if (mainWindow) {
        mainWindow->showNotification("Holzerkennung fehlgeschlagen: " + error, NotificationType::Error);
    }
    // Go back to step 3 to review stitched image
    stepsStack->setCurrentWidget(step3);
}

void ScanWidget::retryStitching() {
    resetToStep1();
}

void ScanWidget::saveScan() {
    // Prompt for scan name
    QString defaultName = QString("Scan %1").arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm"));
    QString scanName = QInputDialog::getText(this, "Scan speichern", 
                                             "Scan Name:", 
                                             QLineEdit::Normal, 
                                             defaultName);
    
    if (scanName.isEmpty()) {
        scanName = defaultName; // Use default if user cancels
    }
    
    // Create Scan object
    Scan scan;
    scan.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    scan.scanName = scanName;
    scan.createdAt = QDateTime::currentDateTime();
    scan.updatedAt = QDateTime(); // null
    scan.latitude = -999.0; // null (no GPS data)
    scan.longitude = -999.0; // null
    scan.processedImageID = QUuid::createUuid().toString(QUuid::WithoutBraces);
    scan.previewImageName = "thumbnail.jpg";
    scan.imageRotation = 0;
    
    // Generate source image IDs
    QStringList sourceFiles = step1->getSelectedFiles();
    for (int i = 0; i < sourceFiles.size(); ++i) {
        scan.sourceImageIDs.append(QUuid::createUuid().toString(QUuid::WithoutBraces));
    }
    
    // Populate analysis results
    scan.analysis.detectedStems = currentDetectionResult.woodRegions.size();
    scan.analysis.detectedArea = scan.analysis.detectedStems * 0.15; // Estimate ~0.15 m² per log
    scan.analysis.estimatedVolume = scan.analysis.detectedArea * 3.0; // Estimate 3m average length
    scan.analysis.aiConfidence = currentDetectionResult.confidence;
    scan.analysis.analysisDate = QDateTime::currentDateTime();
    
    // No corrections yet
    scan.analysis.correctedStems = -1;
    scan.analysis.correctedArea = -1.0;
    scan.analysis.correctedVolume = -1.0;
    scan.analysis.lastEditedAt = QDateTime();
    
    // Save using ScanStorageManager
    bool success = ScanStorageManager::instance()->saveScan(
        scan, 
        currentStitchedImage, 
        currentDetectionResult.processedImage,
        sourceFiles
    );
    
    if (success) {
        emit scanSaved(scan.id);
        
        // Show success notification
        MainWindow* mainWindow = qobject_cast<MainWindow*>(window());
        if (mainWindow) {
            mainWindow->showNotification("Scan erfolgreich gespeichert!", NotificationType::Success);
        }
        
        resetToStep1();
    } else {
        // Show error notification
        MainWindow* mainWindow = qobject_cast<MainWindow*>(window());
        if (mainWindow) {
            mainWindow->showNotification("Fehler beim Speichern des Scans", NotificationType::Error);
        }
    }
}

void ScanWidget::startNewScan() {
    resetToStep1();
}
