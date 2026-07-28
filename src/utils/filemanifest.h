#pragma once

#include <QObject>
#include <QMap>
#include <QString>
#include <QJsonObject>

class FileManifest : public QObject
{
    Q_OBJECT
public:
    explicit FileManifest(QObject* parent = nullptr);

    // Generate manifest from application directory
    static QMap<QString, QString> generateManifest(const QString& directory);
    
    // Calculate SHA256 hash of a file
    static QString calculateFileHash(const QString& filePath);
    
    // Compare two manifests and return list of changed files
    static QStringList compareManifests(const QMap<QString, QString>& local,
                                       const QMap<QString, QString>& remote);
    
    // Convert manifest to JSON
    static QJsonObject manifestToJson(const QMap<QString, QString>& manifest);
    
    // Parse JSON to manifest
    static QMap<QString, QString> jsonToManifest(const QJsonObject& json);
    
    // Get list of files to track (*.exe, *.dll)
    static QStringList getTrackableFiles(const QString& directory);
};
