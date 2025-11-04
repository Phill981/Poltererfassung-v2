#ifndef CUSTOMCONTROLS_H
#define CUSTOMCONTROLS_H

#include <QWidget>
#include <QPushButton>
#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QPainter>
#include <QMouseEvent>

// Modern Toggle Switch
class ToggleSwitch : public QWidget {
    Q_OBJECT
public:
    explicit ToggleSwitch(QWidget *parent = nullptr);
    
    bool isChecked() const { return checked; }
    void setChecked(bool checked);
    
signals:
    void toggled(bool checked);
    
protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    QSize sizeHint() const override { return QSize(50, 28); }
    
private:
    bool checked;
    QColor onColor;
    QColor offColor;
};

// Theme Selector Button (Large clickable card)
class ThemeButton : public QPushButton {
    Q_OBJECT
public:
    explicit ThemeButton(const QString& text, const QString& iconType, QWidget *parent = nullptr);
    
private:
    void setupUI();
    QString themeIconType;
};

// Segmented Control (for text size selection)
class SegmentedControl : public QWidget {
    Q_OBJECT
public:
    explicit SegmentedControl(const QStringList& options, QWidget *parent = nullptr);
    
    int currentIndex() const { return selectedIndex; }
    void setCurrentIndex(int index);
    QString currentText() const;
    
signals:
    void currentIndexChanged(int index);
    
private slots:
    void onButtonClicked();
    
private:
    void setupUI();
    QStringList options;
    QList<QPushButton*> buttons;
    int selectedIndex;
};

#endif // CUSTOMCONTROLS_H

