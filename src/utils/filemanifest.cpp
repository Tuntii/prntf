#include "filemanifest.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QDebug>

FileManifest::FileManifest(QObject* parent)
    : QObject(parent)
{
}

QMap<QString, QString> FileManifest::generateManifest(const QString& directory)
{
    QMap<QString, QString> manifest;
    QStringList files = getTrackableFiles(directory);
    
    for (const QString& relativePath : files) {
        QString fullPath = QDir(directory).filePath(relativePath);
        QString hash = calculateFileHash(fullPath);
        if (!hash.isEmpty()) {
            manifest[relativePath] = hash;
        }
    }
    
    return manifest;
}

QString FileManifest::calculateFileHash(const QString& filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Failed to open file for hashing:" << filePath;
        return QString();
    }
    
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!hash.addData(&file)) {
        qWarning() << "Failed to hash file:" << filePath;
        return QString();
    }
    
    return QString(hash.result().toHex());
}

QStringList FileManifest::compareManifests(const QMap<QString, QString>& local,
                                          const QMap<QString, QString>& remote)
{
    QStringList changedFiles;
    
    // Check for new or modified files
    for (auto it = remote.constBegin(); it != remote.constEnd(); ++it) {
        const QString& path = it.key();
        const QString& remoteHash = it.value();
        
        if (!local.contains(path) || local[path] != remoteHash) {
            changedFiles.append(path);
        }
    }
    
    return changedFiles;
}

QJsonObject FileManifest::manifestToJson(const QMap<QString, QString>& manifest)
{
    QJsonObject json;
    QJsonObject filesObj;
    
    for (auto it = manifest.constBegin(); it != manifest.constEnd(); ++it) {
        filesObj[it.key()] = it.value();
    }
    
    json["files"] = filesObj;
    return json;
}

QMap<QString, QString> FileManifest::jsonToManifest(const QJsonObject& json)
{
    QMap<QString, QString> manifest;
    
    if (!json.contains("files")) {
        return manifest;
    }
    
    QJsonObject filesObj = json["files"].toObject();
    for (auto it = filesObj.constBegin(); it != filesObj.constEnd(); ++it) {
        manifest[it.key()] = it.value().toString();
    }
    
    return manifest;
}

QStringList FileManifest::getTrackableFiles(const QString& directory)
{
    QStringList trackableFiles;
    QDir dir(directory);
    
    // Filter for executable and DLL files
    QStringList nameFilters;
    nameFilters << "*.exe" << "*.dll" << "*.qm"; // Include translation files
    
    // Get files in root directory
    QFileInfoList files = dir.entryInfoList(nameFilters, QDir::Files);
    for (const QFileInfo& fileInfo : files) {
        trackableFiles.append(fileInfo.fileName());
    }
    
    // Recursively scan subdirectories
    QFileInfoList subdirs = dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo& subdirInfo : subdirs) {
        QString subdirName = subdirInfo.fileName();
        QDir subdir(subdirInfo.absoluteFilePath());
        
        QFileInfoList subfiles = subdir.entryInfoList(nameFilters, QDir::Files);
        for (const QFileInfo& fileInfo : subfiles) {
            // Store relative path with subdirectory
            trackableFiles.append(subdirName + "/" + fileInfo.fileName());
        }
    }
    
    return trackableFiles;
}
