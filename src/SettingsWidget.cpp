#include "SettingsWidget.h"
#include <QVBoxLayout>
#include <QQuickWidget>
#include <QQmlContext>
#include <QSettings>
#include <QApplication>
#include <QQuickItem>

SettingsWidget::SettingsWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    syncSettingsToUI();

    QObject* qmlRootObject = m_qmlView->rootObject();
    connect(qmlRootObject, SIGNAL(themeChanged()), this, SLOT(syncUIToSettings()));
    connect(qmlRootObject, SIGNAL(useSystemChanged()), this, SLOT(syncUIToSettings()));
    connect(qmlRootObject, SIGNAL(textSizeChanged()), this, SLOT(syncUIToSettings()));
}

void SettingsWidget::setupUI() {
    m_qmlView = new QQuickWidget(this);
    m_qmlView->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_qmlView->setSource(QUrl("qrc:/src/Settings.qml"));

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_qmlView);
}

void SettingsWidget::syncSettingsToUI() {
    QSettings settings("WoodVision", "Poltererfassung");
    
    QString theme = settings.value("appearance/theme", "Dunkel").toString();
    bool useSystem = settings.value("appearance/useSystem", false).toBool();
    QString textSize = settings.value("appearance/textSize", "Standard").toString();

    QQuickItem* rootObject = m_qmlView->rootObject();
    rootObject->setProperty("theme", theme);
    rootObject->setProperty("useSystem", useSystem);
    rootObject->setProperty("textSize", textSize);
    rootObject->setProperty("isDark", theme == "Dunkel");
    rootObject->setProperty("licenseKey", settings.value("license/key", "DEMO-LIZENZ-12345").toString());
    rootObject->setProperty("licenseExpiry", settings.value("license/expiry", "31. Dezember 2026").toString());
    rootObject->setProperty("deviceId", settings.value("license/deviceId", "A4B8-C1D9-E2F7-G3H5").toString());
    rootObject->setProperty("appVersion", QApplication::applicationVersion());
}

void SettingsWidget::syncUIToSettings() {
    QSettings settings("WoodVision", "Poltererfassung");

    QQuickItem* rootObject = m_qmlView->rootObject();
    QString theme = rootObject->property("theme").toString();
    bool useSystem = rootObject->property("useSystem").toBool();
    QString textSize = rootObject->property("textSize").toString();

    settings.setValue("appearance/theme", theme);
    settings.setValue("appearance/useSystem", useSystem);
    settings.setValue("appearance/textSize", textSize);

    emit themeChanged(theme);
    emit settingsChanged();
}