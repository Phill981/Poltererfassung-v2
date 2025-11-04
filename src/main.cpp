#include "MainWindow.h"
#include <QApplication>
#include <QDebug>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    
    QApplication::setApplicationName("Poltererfassung");
    QApplication::setOrganizationName("WoodVision");
    QApplication::setApplicationVersion("1.0.0");
    
    qDebug() << "Starting Poltererfassung Application...";
    
    MainWindow window;
    window.show();
    
    return app.exec();
}