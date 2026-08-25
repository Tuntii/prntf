#include <QCoreApplication>
#include <QCommandLineParser>
#include <QProcess>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>
#include <QFile>
#include <QDir>
#include <QThread>
#include <QTimer>
#include <QEventLoop>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QCryptographicHash>

// Calculate SHA256 hash of a file
QString calculateFileHash(const QString& filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return QString();
    }
    
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!hash.addData(&file)) {
        return QString();
    }
    
    return QString(hash.result().toHex());
}

// Download a file from URL
bool downloadFile(const QString& url, const QString& outputPath, QNetworkAccessManager& manager) {
    QNetworkRequest request;
    request.setUrl(QUrl(url));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(60000); // 60 second timeout
    
    QNetworkReply* reply = manager.get(request);
    
    QEventLoop loop;
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    
    // Add timeout timer
    QTimer timeoutTimer;
    timeoutTimer.setSingleShot(true);
    timeoutTimer.setInterval(60000); // 60 seconds
    QObject::connect(&timeoutTimer, &QTimer::timeout, &loop, &QEventLoop::quit);
    timeoutTimer.start();
    
    loop.exec();
    
    if (!timeoutTimer.isActive()) {
        reply->abort();
        reply->deleteLater();
        return false;
    }
    timeoutTimer.stop();
    
    if (reply->error() != QNetworkReply::NoError) {
        reply->deleteLater();
        return false;
    }
    
    QByteArray data = reply->readAll();
    reply->deleteLater();
    
    QFile file(outputPath);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }
    
    qint64 written = file.write(data);
    file.close();
    
    if (written != data.size()) {
        return false;
    }
    
    return true;
}

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName("Prntf AutoUpdater");
    QCoreApplication::setApplicationVersion("1.0");

    QCommandLineParser parser;
    parser.setApplicationDescription("Auto-updater for Prntf");
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption pidOption("pid", "PID of the application to wait for.", "pid");
    parser.addOption(pidOption);

    QCommandLineOption filesOption("files", "Path to JSON file containing update file list.", "files");
    parser.addOption(filesOption);

    QCommandLineOption dirOption("dir", "Installation directory.", "dir");
    parser.addOption(dirOption);

    QCommandLineOption appOption("app", "Name of the application executable to launch after update.", "app");
    parser.addOption(appOption);

    parser.process(app);

    QString pidStr = parser.value(pidOption);
    QString filesJsonPath = parser.value(filesOption);
    QString dirStr = parser.value(dirOption);
    QString appName = parser.value(appOption);

    if (pidStr.isEmpty() || filesJsonPath.isEmpty() || dirStr.isEmpty() || appName.isEmpty()) {
        parser.showHelp(1);
    }

    qint64 pid = pidStr.toLongLong();

    // 1. Wait for PID to exit
#if defined(Q_OS_WIN)
    while (true) {
        QProcess check;
        check.start("tasklist", QStringList() << "/FI" << QString("PID eq %1").arg(pid));
        check.waitForFinished();
        QString output = check.readAllStandardOutput();
        if (!output.contains(pidStr)) {
            break;
        }
        QThread::sleep(1);
    }
#else
    // On Linux a process is gone once /proc/<pid> no longer exists
    while (QFile::exists(QStringLiteral("/proc/%1").arg(pid))) {
        QThread::sleep(1);
    }
#endif

    // 2. Read file list from JSON
    QFile jsonFile(filesJsonPath);
    if (!jsonFile.open(QIODevice::ReadOnly)) {
        return 1;
    }
    
    QJsonDocument doc = QJsonDocument::fromJson(jsonFile.readAll());
    jsonFile.close();
    
    if (!doc.isArray()) {
        return 1;
    }
    
    QJsonArray fileList = doc.array();

    // 3. Download and verify each file
    QNetworkAccessManager manager;
    QDir installDir(dirStr);
    QDir backupDir(dirStr + "/.backup");
    backupDir.mkpath(".");
    
    QStringList processedFiles;
    
    for (const QJsonValue& fileVal : fileList) {
        QJsonObject fileObj = fileVal.toObject();
        QString path = fileObj["path"].toString();
        QString expectedHash = fileObj["hash"].toString();
        QString url = fileObj["url"].toString();
        
        QString fullPath = installDir.filePath(path);
        QString tempPath = QDir::tempPath() + "/" + path + ".tmp";
        QString backupPath = backupDir.filePath(path);
        
        // Check if file exists and hash matches
        if (QFile::exists(fullPath)) {
             QString localHash = calculateFileHash(fullPath);
             if (localHash == expectedHash) {
                 continue;
             }
        }
        
        // Download to temp location
        if (!downloadFile(url, tempPath, manager)) {
            // Rollback previous files
            for (const QString& processed : processedFiles) {
                QString procBackup = backupDir.filePath(processed);
                QString procFull = installDir.filePath(processed);
                QFile::remove(procFull);
                QFile::copy(procBackup, procFull);
            }
            return 1;
        }
        
        // Verify hash
        QString downloadedHash = calculateFileHash(tempPath);
        if (downloadedHash != expectedHash) {
            QFile::remove(tempPath);
            // Rollback
            for (const QString& processed : processedFiles) {
                QString procBackup = backupDir.filePath(processed);
                QString procFull = installDir.filePath(processed);
                QFile::remove(procFull);
                QFile::copy(procBackup, procFull);
            }
            return 1;
        }
        
        // Create subdirectory if needed
        QFileInfo fileInfo(fullPath);
        QDir parentDir = fileInfo.dir();
        if (!parentDir.exists()) {
            parentDir.mkpath(".");
        }
        
        // Backup existing file if it exists
        if (QFile::exists(fullPath)) {
            // Ensure backup subdirectory exists
            QFileInfo backupFileInfo(backupPath);
            QDir backupParentDir = backupFileInfo.dir();
            if (!backupParentDir.exists()) {
                backupParentDir.mkpath(".");
            }
            
            QFile::remove(backupPath);
            QFile::copy(fullPath, backupPath);
            QFile::remove(fullPath);
        }
        
        // Move temp file to final location
        QFile::rename(tempPath, fullPath);
        processedFiles.append(path);
    }
    
    // Clean up backup directory
    backupDir.removeRecursively();

    // 4. Relaunch
    QString appPath = dirStr + "/" + appName;
    if (!QProcess::startDetached(appPath, QStringList())) {
        return 1;
    }

    return 0;
}
