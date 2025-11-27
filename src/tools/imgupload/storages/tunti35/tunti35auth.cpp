// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2024 Flameshot Contributors

#include "tunti35auth.h"
#include "tunti35config.h"
#include <QDateTime>
#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageAuthenticationCode>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSslError>
#include <QSysInfo>

Tunti35Auth::Tunti35Auth(QObject* parent)
  : QObject(parent)
  , m_networkManager(new QNetworkAccessManager(this))
{
}

QString Tunti35Auth::generateSignature(const QString& apiKey,
                                       qint64 timestamp,
                                       const QByteArray& body)
{
    // Create message string in format "timestamp:request_body"
    QString message = QString::number(timestamp) + ":" + QString::fromUtf8(body);
    
    // Compute HMAC-SHA256 hash
    QByteArray hash = QMessageAuthenticationCode::hash(
        message.toUtf8(),
        apiKey.toUtf8(),
        QCryptographicHash::Sha256
    );
    
    // Return as hexadecimal string
    return QString::fromLatin1(hash.toHex());
}

qint64 Tunti35Auth::getCurrentTimestamp()
{
    // Return current Unix timestamp in seconds
    return QDateTime::currentSecsSinceEpoch();
}

void Tunti35Auth::registerDevice(const QString& deviceId)
{
    qDebug() << "[Tunti35Auth::registerDevice] START";
    qDebug() << "[Tunti35Auth::registerDevice] Device ID:" << deviceId;
    
    // Create device info object
    QJsonObject deviceInfo;
    deviceInfo["platform"] = "desktop";
    deviceInfo["version"] = "1.0.0";
    deviceInfo["os"] = QSysInfo::prettyProductName();
    
    // Create registration payload
    QJsonObject payload;
    payload["device_id"] = deviceId;
    payload["device_info"] = deviceInfo;
    
    QJsonDocument doc(payload);
    QByteArray postData = doc.toJson();
    
    qDebug() << "[Tunti35Auth::registerDevice] Payload:" << QString::fromUtf8(postData);
    
    // Create request
    QUrl url("https://prn.tf/api/v1/register");
    QNetworkRequest request(url);
    
    // Force HTTP/1.1 to preserve header case (HTTP/2 lowercases headers)
    request.setAttribute(QNetworkRequest::Http2AllowedAttribute, false);
    
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setHeader(QNetworkRequest::UserAgentHeader, "CacheCX/1.0");
    
    QString apiKey = Tunti35Config::apiKey();
    qDebug() << "[Tunti35Auth::registerDevice] API Key:" << apiKey.left(10) + "...";
    qDebug() << "[Tunti35Auth::registerDevice] Full API Key:" << apiKey;
    request.setRawHeader("X-API-Key", apiKey.toUtf8());
    
    // Debug: print all headers
    qDebug() << "[Tunti35Auth::registerDevice] Request headers:";
    for (const auto& header : request.rawHeaderList()) {
        qDebug() << "  " << QString::fromUtf8(header) << ":" << QString::fromUtf8(request.rawHeader(header));
    }
    
    qDebug() << "[Tunti35Auth::registerDevice] Sending POST to:" << url.toString();
    
    // Send POST request
    QNetworkReply* reply = m_networkManager->post(request, postData);
    
    // Ignore SSL errors for now (for debugging)
    connect(reply, QOverload<const QList<QSslError>&>::of(&QNetworkReply::sslErrors),
            [reply](const QList<QSslError>& errors) {
                qDebug() << "[Tunti35Auth] SSL Errors:";
                for (const auto& error : errors) {
                    qDebug() << "  " << error.errorString();
                }
                reply->ignoreSslErrors();
            });
    
    // Connect reply to handler
    connect(reply, &QNetworkReply::finished, this, &Tunti35Auth::handleRegistrationReply);
}

void Tunti35Auth::login(const QString& username, const QString& password)
{
    qDebug() << "[Tunti35Auth::login] START";
    qDebug() << "[Tunti35Auth::login] Username:" << username;
    
    // Create login payload
    QJsonObject payload;
    payload["username"] = username;
    payload["password"] = password;
    
    QJsonDocument doc(payload);
    QByteArray postData = doc.toJson();
    
    qDebug() << "[Tunti35Auth::login] Payload:" << QString::fromUtf8(postData);
    
    // Create request
    QUrl url("https://prn.tf/api/v1/login");
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    
    QString apiKey = Tunti35Config::apiKey();
    QString sessionToken = Tunti35Config::sessionToken();
    
    qDebug() << "[Tunti35Auth::login] API Key:" << apiKey.left(10) + "...";
    qDebug() << "[Tunti35Auth::login] Session Token:" << sessionToken.left(10) + "...";
    
    request.setRawHeader("X-API-Key", apiKey.toUtf8());
    request.setRawHeader("X-Session-Token", sessionToken.toUtf8());
    
    qDebug() << "[Tunti35Auth::login] Sending POST request to" << url.toString();
    
    // Send POST request
    QNetworkReply* reply = m_networkManager->post(request, postData);
    
    // Connect reply to handler
    connect(reply, &QNetworkReply::finished, this, &Tunti35Auth::handleLoginReply);
}

void Tunti35Auth::handleRegistrationReply()
{
    qDebug() << "[Tunti35Auth::handleRegistrationReply] START";
    
    QNetworkReply* reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) {
        qDebug() << "[Tunti35Auth::handleRegistrationReply] ERROR: No reply object";
        return;
    }
    
    reply->deleteLater();
    
    qDebug() << "[Tunti35Auth::handleRegistrationReply] HTTP Status:" << reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    qDebug() << "[Tunti35Auth::handleRegistrationReply] Error code:" << reply->error();
    qDebug() << "[Tunti35Auth::handleRegistrationReply] Error string:" << reply->errorString();
    
    // Read response data
    QByteArray responseData = reply->readAll();
    qDebug() << "[Tunti35Auth::handleRegistrationReply] Response data:" << QString::fromUtf8(responseData);
    
    if (reply->error() == QNetworkReply::NoError) {
        QJsonDocument response = QJsonDocument::fromJson(responseData);
        QJsonObject json = response.object();
        
        qDebug() << "[Tunti35Auth::handleRegistrationReply] JSON success:" << json.value("success").toBool();
        
        if (json.value("success").toBool()) {
            // Extract session token directly from root (not from data object)
            QString sessionToken = json.value("session_token").toString();
            
            qDebug() << "[Tunti35Auth::handleRegistrationReply] Session token length:" << sessionToken.length();
            qDebug() << "[Tunti35Auth::handleRegistrationReply] Session token:" << sessionToken.left(16) + "...";
            
            if (!sessionToken.isEmpty()) {
                emit registrationSuccess(sessionToken);
            } else {
                emit registrationFailed("No session token in response");
            }
        } else {
            // Extract error message
            QJsonObject error = json.value("error").toObject();
            QString errorMsg = error.value("message").toString();
            if (errorMsg.isEmpty()) {
                errorMsg = "Registration failed";
            }
            qDebug() << "[Tunti35Auth::handleRegistrationReply] Registration failed:" << errorMsg;
            emit registrationFailed(errorMsg);
        }
    } else {
        qDebug() << "[Tunti35Auth::handleRegistrationReply] Network error:" << reply->errorString();
        emit registrationFailed(reply->errorString());
    }
}

void Tunti35Auth::handleLoginReply()
{
    qDebug() << "[Tunti35Auth::handleLoginReply] START";
    
    QNetworkReply* reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) {
        qDebug() << "[Tunti35Auth::handleLoginReply] ERROR: Reply is null";
        return;
    }
    
    reply->deleteLater();
    
    qDebug() << "[Tunti35Auth::handleLoginReply] HTTP Status:" << reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    qDebug() << "[Tunti35Auth::handleLoginReply] Network Error:" << reply->error();
    
    // Read response data
    QByteArray responseData = reply->readAll();
    QString rawResponse = QString::fromUtf8(responseData);
    
    qDebug() << "[Tunti35Auth::handleLoginReply] Raw Response:" << rawResponse;
    
    if (reply->error() == QNetworkReply::NoError) {
        QJsonDocument response = QJsonDocument::fromJson(responseData);
        QJsonObject json = response.object();
        
        qDebug() << "[Tunti35Auth::handleLoginReply] Success field:" << json.value("success").toBool();
        
        if (json.value("success").toBool()) {
            // Extract JWT token - check root level first, then data object
            QString jwtToken;
            
            // Try root level "token" field
            if (json.contains("token") && json.value("token").isString()) {
                jwtToken = json.value("token").toString();
                qDebug() << "[Tunti35Auth::handleLoginReply] Found token at root level";
            }
            
            // Try data object if not found at root
            if (jwtToken.isEmpty() && json.contains("data")) {
                QJsonObject data = json.value("data").toObject();
                if (data.contains("jwt_token")) {
                    jwtToken = data.value("jwt_token").toString();
                    qDebug() << "[Tunti35Auth::handleLoginReply] Found jwt_token in data object";
                } else if (data.contains("token")) {
                    jwtToken = data.value("token").toString();
                    qDebug() << "[Tunti35Auth::handleLoginReply] Found token in data object";
                }
            }
            
            qDebug() << "[Tunti35Auth::handleLoginReply] JWT Token length:" << jwtToken.length();
            
            if (!jwtToken.isEmpty()) {
                qDebug() << "[Tunti35Auth::handleLoginReply] Login SUCCESS";
                emit loginSuccess(jwtToken);
            } else {
                qDebug() << "[Tunti35Auth::handleLoginReply] ERROR: No JWT token in response";
                emit loginFailed("No JWT token in response");
            }
        } else {
            // Extract error message
            QJsonObject error = json.value("error").toObject();
            QString errorMsg = error.value("message").toString();
            if (errorMsg.isEmpty()) {
                errorMsg = "Login failed";
            }
            qDebug() << "[Tunti35Auth::handleLoginReply] Login FAILED:" << errorMsg;
            emit loginFailed(errorMsg);
        }
    } else {
        QString errorMsg = reply->errorString();
        qDebug() << "[Tunti35Auth::handleLoginReply] Network ERROR:" << errorMsg;
        emit loginFailed(errorMsg);
    }
}
