#include "CustomControls.h"
#include <QPropertyAnimation>
#include <QPainterPath>

// ============================================================================
// ToggleSwitch Implementation
// ============================================================================

ToggleSwitch::ToggleSwitch(QWidget *parent)
    : QWidget(parent)
    , checked(false)
    , onColor("#B1C80A")
    , offColor("#3A3A3A")
{
    setFixedSize(50, 28);
    setCursor(Qt::PointingHandCursor);
}

void ToggleSwitch::setChecked(bool isChecked) {
    if (checked != isChecked) {
        checked = isChecked;
        update();
        emit toggled(checked);
    }
}

void ToggleSwitch::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    // Background track
    QColor trackColor = checked ? onColor : offColor;
    painter.setBrush(trackColor);
    painter.setPen(Qt::NoPen);
    
    QRect trackRect = rect();
    int radius = trackRect.height() / 2;
    painter.drawRoundedRect(trackRect, radius, radius);
    
    // Thumb (circle)
    int thumbSize = trackRect.height() - 6;
    int thumbX = checked ? (trackRect.width() - thumbSize - 3) : 3;
    int thumbY = 3;
    
    painter.setBrush(Qt::white);
    painter.drawEllipse(thumbX, thumbY, thumbSize, thumbSize);
}

void ToggleSwitch::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        setChecked(!checked);
    }
    QWidget::mousePressEvent(event);
}

// ============================================================================
// ThemeButton Implementation
// ============================================================================

ThemeButton::ThemeButton(const QString& text, const QString& iconType, QWidget *parent)
    : QPushButton(parent)
    , themeIconType(iconType)
{
    setupUI();
    setText(text);
}

void ThemeButton::setupUI() {
    setCheckable(true);
    setMinimumHeight(100);
    setMinimumWidth(150);
    setCursor(Qt::PointingHandCursor);
    
    // Create icon based on type
    QString iconText;
    if (themeIconType == "sun") {
        iconText = "☀️";
    } else {
        iconText = "🌙";
    }
    
    // Style will be applied by parent stylesheet
    setObjectName("themeButton");
}

// ============================================================================
// SegmentedControl Implementation
// ============================================================================

SegmentedControl::SegmentedControl(const QStringList& opts, QWidget *parent)
    : QWidget(parent)
    , options(opts)
    , selectedIndex(0)
{
    setupUI();
}

void SegmentedControl::setupUI() {
    QHBoxLayout* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    
    for (int i = 0; i < options.size(); ++i) {
        QPushButton* button = new QPushButton(options[i], this);
        button->setCheckable(true);
        button->setMinimumHeight(44);
        button->setMinimumWidth(120);
        button->setCursor(Qt::PointingHandCursor);
        button->setObjectName("segmentButton");
        button->setProperty("position", i == 0 ? "first" : (i == options.size() - 1 ? "last" : "middle"));
        
        connect(button, &QPushButton::clicked, this, &SegmentedControl::onButtonClicked);
        
        buttons.append(button);
        layout->addWidget(button);
    }
    
    if (!buttons.isEmpty()) {
        buttons[0]->setChecked(true);
    }
    
    setLayout(layout);
}

void SegmentedControl::setCurrentIndex(int index) {
    if (index >= 0 && index < buttons.size() && index != selectedIndex) {
        buttons[selectedIndex]->setChecked(false);
        selectedIndex = index;
        buttons[selectedIndex]->setChecked(true);
        emit currentIndexChanged(selectedIndex);
    }
}

QString SegmentedControl::currentText() const {
    if (selectedIndex >= 0 && selectedIndex < options.size()) {
        return options[selectedIndex];
    }
    return QString();
}

void SegmentedControl::onButtonClicked() {
    QPushButton* clickedButton = qobject_cast<QPushButton*>(sender());
    if (clickedButton) {
        int index = buttons.indexOf(clickedButton);
        if (index >= 0) {
            setCurrentIndex(index);
        }
    }
}

