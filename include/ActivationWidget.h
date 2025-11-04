#ifndef ACTIVATIONWIDGET_H
#define ACTIVATIONWIDGET_H

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>

class ActivationWidget : public QWidget {
    Q_OBJECT
public:
    explicit ActivationWidget(QWidget *parent = nullptr);

signals:
    void activationSuccess();
    void activationFailed(const QString& error);

private slots:
    void onActivateClicked();

private:
    void setupUI();
    bool validateLicenseKey(const QString& key);
    
    QLabel* logoLabel;
    QLabel* titleLabel;
    QLabel* instructionLabel;
    QLineEdit* licenseInput;
    QPushButton* activateButton;
    QLabel* errorLabel;
};

#endif // ACTIVATIONWIDGET_H

