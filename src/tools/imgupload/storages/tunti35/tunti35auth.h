// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2024 Flameshot Contributors

#pragma once

#include <QObject>
#include <QString>
#include <QNetworkAccessManager>

class Tunti35Auth : public QObject
{
    Q_OBJECT
    
public:
    explicit Tunti35Auth(QObject* parent = nullptr);
    
    // Signature generation
    static QString generateSignature(const QString& apiKey,
                                    qint64 timestamp,
                                    const QByteArray& body);
    
    // Timestamp generation
    static qint64 getCurrentTimestamp();
    
    // Device registration
    void registerDevice(const QString& deviceId);
    
    // User login (optional)
    void login(const QString& username, const QString& password);
    
signals:
    void registrationSuccess(const QString& sessionToken);
    void registrationFailed(const QString& error);
    void loginSuccess(const QString& jwtToken);
    void loginFailed(const QString& error);
    
private slots:
    void handleRegistrationReply();
    void handleLoginReply();
    
private:
    QNetworkAccessManager* m_networkManager;
};
