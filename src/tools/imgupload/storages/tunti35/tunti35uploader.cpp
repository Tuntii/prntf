// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2024 Flameshot Contributors

#include "tunti35uploader.h"
#include "tunti35auth.h"
#include "tunti35config.h"
#include "src/utils/confighandler.h"
#include "src/utils/filenamehandler.h"
#include "src/utils/history.h"
#include "src/widgets/loadspinner.h"
#include "src/widgets/notificationwidget.h"
#include "src/widgets/tunti35sharedialog.h"
#include <QBuffer>
#include <QDesktopServices>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QShortcut>
#include <QTimer>

Tunti35Uploader::Tunti35Uploader(const QPixmap& capture, QWidget* parent)
  : ImgUploaderBase(capture, parent)
  , m_NetworkAM(nullptr)
  , m_auth(nullptr)
  , m_requestInfo("")
  , m_isRetrying(false)
{
    
    setWindowTitle(tr("Uploading to prn.tf..."));
    setWindowFlags(Qt::Dialog | Qt::WindowStaysOnTopHint);
    setMinimumSize(400, 150);
    
    m_NetworkAM = new QNetworkAccessManager(this);
    connect(m_NetworkAM,
            &QNetworkAccessManager::finished,
            this,
            &Tunti35Uploader::handleReply);
    
    // Initialize auth handler
    m_auth = new Tunti35Auth(this);
    connect(m_auth,
            &Tunti35Auth::registrationSuccess,
            this,
            &Tunti35Uploader::handleRegistrationSuccess);
    connect(m_auth,
            &Tunti35Auth::registrationFailed,
            this,
            &Tunti35Uploader::handleRegistrationFailed);
    
    // Start upload after a short delay to ensure window is shown
    QTimer::singleShot(100, this, [this]() {
        upload();
    });
    
}

void Tunti35Uploader::handleReply(QNetworkReply* reply)
{
    
    // Clean up reply
    reply->deleteLater();
    
    if (spinner()) {
        spinner()->deleteLater();
    }
    
    m_currentImageName.clear();
    
    // Read response data first
    QByteArray responseData = reply->readAll();
    
    // Show raw response for debugging
    QString rawResponse = QString::fromUtf8(responseData);
    QString statusInfo = QString("%1\n\nStatus Code: %2\n\nRaw Response:\n%3")
                            .arg(m_requestInfo)
                            .arg(reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt())
                            .arg(rawResponse);
    
    if (reply->error() == QNetworkReply::NoError) {
        QJsonDocument response = QJsonDocument::fromJson(responseData);
        QJsonObject json = response.object();
        
        if (json.value("success").toBool()) {
            // Reset retry flag on success
            m_isRetrying = false;
            
            // Extract data object from response
            QJsonObject data = json.value("data").toObject();
            
            // Extract the share URL from data object
            m_shareUrl = data.value("share_url").toString();
            QString imageUrl = "https://prn.tf" + data.value("url").toString();
            
            setImageURL(QUrl(m_shareUrl));
            
            // Save to history
            QString filename = data.value("filename").toString();
            QString id = data.value("id").toString();
            
            m_currentImageName = filename;
            
            // Save image to history
            History history;
            m_currentImageName = history.packFileName("tunti35", id, filename);
            history.save(pixmap(), m_currentImageName);
            
            // Show custom Lightshot-style share dialog with no parent
            auto* shareDialog = new Tunti35ShareDialog(pixmap(), m_shareUrl, nullptr);
            shareDialog->setAttribute(Qt::WA_DeleteOnClose);
            shareDialog->show();
            
            emit uploadOk(QUrl(m_shareUrl));
            
            // Close the upload dialog after showing share dialog
            QTimer::singleShot(100, this, &Tunti35Uploader::close);
        } else {
            // Parse error object with code and message fields
            QJsonObject error = json.value("error").toObject();
            QString errorCode = error.value("code").toString();
            QString errorMessage = error.value("message").toString();
            
            // If no structured error, fall back to message field
            if (errorCode.isEmpty()) {
                errorMessage = json.value("message").toString();
                if (errorMessage.isEmpty()) {
                    errorMessage = tr("Unknown error");
                }
                setInfoLabelText(tr("Upload failed: ") + errorMessage + "\n\n" + statusInfo);
                new QShortcut(Qt::Key_Escape, this, SLOT(close()));
                return;
            }
            
            // Handle INVALID_SESSION error: clear session token, re-register device, retry upload once
            if (errorCode == "INVALID_SESSION") {
                if (!m_isRetrying) {
                    m_isRetrying = true;
                    Tunti35Config::setSessionToken("");
                    setInfoLabelText(tr("Session expired. Re-registering device..."));
                    
                    // Trigger re-registration
                    QString deviceId = Tunti35Config::deviceId();
                    if (!deviceId.isEmpty()) {
                        m_auth->registerDevice(deviceId);
                    } else {
                        setInfoLabelText(tr("Error: Device ID not found. Please restart the application."));
                        new QShortcut(Qt::Key_Escape, this, SLOT(close()));
                    }
                    return;
                } else {
                    setInfoLabelText(tr("Session re-registration failed. Please try again later."));
                    new QShortcut(Qt::Key_Escape, this, SLOT(close()));
                    return;
                }
            }
            
            // Handle DEVICE_NOT_REGISTERED error: register device, retry upload once
            if (errorCode == "DEVICE_NOT_REGISTERED") {
                if (!m_isRetrying) {
                    m_isRetrying = true;
                    setInfoLabelText(tr("Device not registered. Registering..."));
                    
                    // Trigger device registration
                    QString deviceId = Tunti35Config::deviceId();
                    if (deviceId.isEmpty()) {
                        deviceId = Tunti35Config::generateDeviceId();
                        Tunti35Config::setDeviceId(deviceId);
                    }
                    m_auth->registerDevice(deviceId);
                    return;
                } else {
                    setInfoLabelText(tr("Device registration failed. Please try again later."));
                    new QShortcut(Qt::Key_Escape, this, SLOT(close()));
                    return;
                }
            }
            
            // Handle INVALID_JWT error: clear JWT token, retry upload as anonymous
            if (errorCode == "INVALID_JWT") {
                Tunti35Config::setJwtToken("");
                if (!m_isRetrying) {
                    m_isRetrying = true;
                    setInfoLabelText(tr("Login expired. Uploading as anonymous user..."));
                    QTimer::singleShot(1000, this, &Tunti35Uploader::upload);
                    return;
                } else {
                    setInfoLabelText(tr("Upload failed after JWT token cleared. Please try again."));
                    new QShortcut(Qt::Key_Escape, this, SLOT(close()));
                    return;
                }
            }

            // Handle UNAUTHORIZED / NOT_AUTHORIZED error: token expired, clear and retry
            if (errorCode == "UNAUTHORIZED" || errorCode == "NOT_AUTHORIZED") {
                Tunti35Config::setJwtToken("");
                if (!m_isRetrying) {
                    m_isRetrying = true;
                    setInfoLabelText(tr("Authorization expired. Uploading as anonymous user..."));
                    QTimer::singleShot(1000, this, &Tunti35Uploader::upload);
                    return;
                } else {
                    setInfoLabelText(tr("Upload failed after authorization cleared. Please try again."));
                    new QShortcut(Qt::Key_Escape, this, SLOT(close()));
                    return;
                }
            }
            
            // Handle RATE_LIMIT_EXCEEDED error: display user-friendly message without retry
            if (errorCode == "RATE_LIMIT_EXCEEDED") {
                setInfoLabelText(tr("Rate limit exceeded. Please wait and try again later."));
                new QShortcut(Qt::Key_Escape, this, SLOT(close()));
                return;
            }
            
            // Handle INVALID_SIGNATURE error: display security verification failure message
            if (errorCode == "INVALID_SIGNATURE") {
                setInfoLabelText(tr("Security verification failed. Please update the application."));
                new QShortcut(Qt::Key_Escape, this, SLOT(close()));
                return;
            }
            
            // Handle TIMESTAMP_EXPIRED error: display system clock warning message
            if (errorCode == "TIMESTAMP_EXPIRED") {
                setInfoLabelText(tr("Request timestamp expired. Please check your system clock."));
                new QShortcut(Qt::Key_Escape, this, SLOT(close()));
                return;
            }
            
            // Handle any other error codes
            if (errorMessage.isEmpty()) {
                errorMessage = tr("Unknown error");
            }
            setInfoLabelText(tr("Upload failed: ") + errorMessage + "\n\n" + statusInfo);
            new QShortcut(Qt::Key_Escape, this, SLOT(close()));
        }
    } else {
        // Handle HTTP 401/403 Unauthorized - JWT token likely expired
        int httpStatus = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if ((httpStatus == 401 || httpStatus == 403) && !m_isRetrying) {
            m_isRetrying = true;
            Tunti35Config::setJwtToken("");
            setInfoLabelText(tr("Authorization expired. Uploading as anonymous user..."));
            QTimer::singleShot(1000, this, &Tunti35Uploader::upload);
            return;
        }

        QString errorMsg = reply->errorString();
        setInfoLabelText(tr("Network error: ") + errorMsg + "\n\n" + statusInfo);
        new QShortcut(Qt::Key_Escape, this, SLOT(close()));
    }
}

void Tunti35Uploader::upload()
{
    
    // Check if device is registered
    if (!Tunti35Config::isDeviceRegistered()) {
        setInfoLabelText(tr("Registering device..."));
        
        // Generate device ID if not exists
        QString deviceId = Tunti35Config::deviceId();
        if (deviceId.isEmpty()) {
            deviceId = Tunti35Config::generateDeviceId();
            Tunti35Config::setDeviceId(deviceId);
        }
        
        // Trigger device registration
        m_auth->registerDevice(deviceId);
        return;
    }
    
    
    // Validate pixmap before processing
    
    if (pixmap().isNull() || pixmap().width() == 0 || pixmap().height() == 0) {
        setInfoLabelText(tr("Error: Invalid screenshot"));
        new QShortcut(Qt::Key_Escape, this, SLOT(close()));
        return;
    }
    
    // Convert pixmap to base64
    QByteArray byteArray;
    QBuffer buffer(&byteArray);
    if (!buffer.open(QIODevice::WriteOnly)) {
        setInfoLabelText(tr("Error: Failed to prepare image data"));
        new QShortcut(Qt::Key_Escape, this, SLOT(close()));
        return;
    }
    
    if (!pixmap().save(&buffer, "PNG")) {
        setInfoLabelText(tr("Error: Failed to encode image"));
        new QShortcut(Qt::Key_Escape, this, SLOT(close()));
        return;
    }
    buffer.close();
    
    
    QString base64Image = QString("data:image/png;base64,") + 
                         byteArray.toBase64();
    
    
    // Create metadata object
    QJsonObject metadata;
    metadata["app_name"] = "flameshot";
    metadata["version"] = "1.0.0";
#ifdef Q_OS_WIN
    metadata["platform"] = "Windows";
#elif defined(Q_OS_MAC)
    metadata["platform"] = "macOS";
#elif defined(Q_OS_LINUX)
    metadata["platform"] = "Linux";
#else
    metadata["platform"] = "desktop";
#endif
    
    // Create JSON payload with metadata
    QJsonObject jsonPayload;
    jsonPayload["image"] = base64Image;
    jsonPayload["metadata"] = metadata;
    
    QJsonDocument doc(jsonPayload);
    QByteArray postData = doc.toJson();
    
    // Retrieve session token
    QString sessionToken = Tunti35Config::sessionToken();
    
    // Generate current timestamp
    qint64 timestamp = Tunti35Auth::getCurrentTimestamp();
    
    // Generate request signature
    QString apiKey = Tunti35Config::apiKey();
    QString signature = Tunti35Auth::generateSignature(apiKey, timestamp, postData);
    
    // Store request info for debugging (only used in error messages)
    m_requestInfo = QString("REQUEST INFO:\n"
                           "URL: https://prn.tf/api/v1/upload\n"
                           "Method: POST\n"
                           "Content-Type: application/json\n"
                           "User-Agent: Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36\n"
                           "X-API-Key: %1\n"
                           "X-Session-Token: %2\n"
                           "X-Request-Timestamp: %3\n"
                           "X-Request-Signature: %4\n"
                           "Payload size: %5 bytes\n"
                           "Image size: %6 bytes (base64)")
                       .arg(apiKey.left(10) + "...")
                       .arg(sessionToken.left(10) + "...")
                       .arg(timestamp)
                       .arg(signature.left(16) + "...")
                       .arg(postData.size())
                       .arg(base64Image.size());
    
    // Show simple uploading message
    setInfoLabelText(tr("Uploading to prn.tf..."));
    
    // Create request
    QUrl url("https://prn.tf/api/v1/upload");
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setHeader(QNetworkRequest::UserAgentHeader, "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36");
    
    // Add secure API headers
    request.setRawHeader("X-API-Key", apiKey.toUtf8());
    request.setRawHeader("X-Session-Token", sessionToken.toUtf8());
    request.setRawHeader("X-Request-Signature", signature.toUtf8());
    request.setRawHeader("X-Request-Timestamp", QString::number(timestamp).toUtf8());
    
    // Add optional JWT token if available
    QString jwtToken = Tunti35Config::jwtToken();
    if (!jwtToken.isEmpty()) {
        request.setRawHeader("Authorization", QString("Bearer %1").arg(jwtToken).toUtf8());
    } else {
    }
    
    // Set timeout (30 seconds)
    request.setTransferTimeout(30000);
    
    // Send POST request (asynchronous)
    QNetworkReply* reply = m_NetworkAM->post(request, postData);
    
    // Handle network errors
    connect(reply, &QNetworkReply::errorOccurred, this, [this, reply]() {
        if (spinner()) {
            spinner()->deleteLater();
        }
        setInfoLabelText(tr("Network error: ") + reply->errorString());
    });
}

void Tunti35Uploader::deleteImage(const QString& fileName, const QString& deleteToken)
{
    Q_UNUSED(fileName)
    
    // Open the share URL for deletion (user can delete from the web interface)
    bool successful = QDesktopServices::openUrl(QUrl(m_shareUrl));
    if (!successful) {
        notification()->showMessage(tr("Unable to open the URL."));
    }
    
    emit deleteOk();
}

void Tunti35Uploader::handleRegistrationSuccess(const QString& sessionToken)
{
    // Store the session token
    Tunti35Config::setSessionToken(sessionToken);
    
    // Reset retry flag
    m_isRetrying = false;
    
    // Proceed with upload
    setInfoLabelText(tr("Device registered successfully. Uploading..."));
    QTimer::singleShot(500, this, &Tunti35Uploader::upload);
}

void Tunti35Uploader::handleRegistrationFailed(const QString& error)
{
    // Display error message
    if (spinner()) {
        spinner()->deleteLater();
    }
    
    setInfoLabelText(tr("Device registration failed: ") + error);
    new QShortcut(Qt::Key_Escape, this, SLOT(close()));
}
