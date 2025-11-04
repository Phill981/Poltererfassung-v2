#include "ConfigManager.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QDebug>

ConfigManager& ConfigManager::getInstance() {
    static ConfigManager instance;
    return instance;
}

bool ConfigManager::loadConfig(const QString& configPath) {
    QFile file(configPath);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Could not open config file:" << configPath;
        // Set default values
        primaryColor = QColor(52, 152, 219);
        secondaryColor = QColor(46, 204, 113);
        accentColor = QColor(231, 76, 60);
        backgroundColor = QColor(44, 62, 80);
        textColor = QColor(236, 240, 241);
        logoPath = "assets/logo.png";
        appName = "Wood Vision App";
        return false;
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull() || !doc.isObject()) {
        qWarning() << "Invalid JSON in config file";
        return false;
    }

    QJsonObject json = doc.object();
    
    // Parse colors
    if (json.contains("colors") && json["colors"].isObject()) {
        QJsonObject colors = json["colors"].toObject();
        primaryColor = parseColor(colors["primary"].toObject());
        secondaryColor = parseColor(colors["secondary"].toObject());
        accentColor = parseColor(colors["accent"].toObject());
        backgroundColor = parseColor(colors["background"].toObject());
        textColor = parseColor(colors["text"].toObject());
    }
    
    // Parse logo path
    if (json.contains("logo")) {
        logoPath = json["logo"].toString();
    }
    
    // Parse app name
    if (json.contains("appName")) {
        appName = json["appName"].toString();
    }

    qDebug() << "Config loaded successfully";
    return true;
}

QColor ConfigManager::parseColor(const QJsonObject& obj) const {
    if (obj.isEmpty()) {
        return QColor(255, 255, 255);
    }
    
    int r = obj["r"].toInt(255);
    int g = obj["g"].toInt(255);
    int b = obj["b"].toInt(255);
    int a = obj.contains("a") ? obj["a"].toInt(255) : 255;
    
    return QColor(r, g, b, a);
}
