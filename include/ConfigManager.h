#ifndef CONFIGMANAGER_H
#define CONFIGMANAGER_H

#include <QColor>
#include <QString>
#include <QJsonObject>
#include <memory>

class ConfigManager {
public:
    static ConfigManager& getInstance();
    
    bool loadConfig(const QString& configPath = "config.json");
    
    QColor getPrimaryColor() const { return primaryColor; }
    QColor getSecondaryColor() const { return secondaryColor; }
    QColor getAccentColor() const { return accentColor; }
    QColor getBackgroundColor() const { return backgroundColor; }
    QColor getTextColor() const { return textColor; }
    QString getLogoPath() const { return logoPath; }
    QString getAppName() const { return appName; }
    
private:
    ConfigManager() = default;
    ConfigManager(const ConfigManager&) = delete;
    ConfigManager& operator=(const ConfigManager&) = delete;
    
    QColor primaryColor;
    QColor secondaryColor;
    QColor accentColor;
    QColor backgroundColor;
    QColor textColor;
    QString logoPath;
    QString appName;
    
    QColor parseColor(const QJsonObject& obj) const;
};

#endif // CONFIGMANAGER_H
