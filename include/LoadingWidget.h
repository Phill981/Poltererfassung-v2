#ifndef LOADINGWIDGET_H
#define LOADINGWIDGET_H

#include <QWidget>
#include <QLabel>
#include <QMovie>

class LoadingWidget : public QWidget {
    Q_OBJECT
public:
    explicit LoadingWidget(QWidget *parent = nullptr);
    void startAnimation();
    void stopAnimation();

private:
    void setupUI();
    
    QLabel* logoLabel;
    QLabel* loadingLabel;
    QLabel* spinnerLabel;
};

#endif // LOADINGWIDGET_H

