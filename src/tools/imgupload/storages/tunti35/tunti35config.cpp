// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2024 Flameshot Contributors

#include "tunti35config.h"
#include "src/utils/confighandler.h"
#include <QCoreApplication>
#include <QDebug>
#include <QThread>
#include <QUuid>
#include <QVariant>

// Configuration keys with "tunti35/" prefix
const QString Tunti35Config::KEY_DEVICE_ID = QStringLiteral("tunti35/device_id");
const QString Tunti35Config::KEY_SESSION_TOKEN = QStringLiteral("tunti35/session_token");
const QString Tunti35Config::KEY_JWT_TOKEN = QStringLiteral("tunti35/jwt_token");

// Hardcoded API key value
const QString Tunti35Config::API_KEY_VALUE = QStringLiteral("a7f3c8e9d2b4f6a1c5e8d9f2b3a6c7e4d8f1a2b5c6e9f3a7b4c8d1e5f2a9b6c3");

QString Tunti35Config::apiKey()
{
    return API_KEY_VALUE;
}

QString Tunti35Config::deviceId()
{
    ConfigHandler config;
    QString id = config.value(KEY_DEVICE_ID).toString();
    
    // Generate and store a new device ID if one doesn't exist
    if (id.isEmpty()) {
        id = generateDeviceId();
        setDeviceId(id);
    }
    
    return id;
}

QString Tunti35Config::generateDeviceId()
{
    // Generate a new UUID for the device
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

void Tunti35Config::setDeviceId(const QString& id)
{
    ConfigHandler config;
    config.setValue(KEY_DEVICE_ID, id);
}

QString Tunti35Config::sessionToken()
{
    qDebug() << "[Tunti35Config::sessionToken] START";
    qDebug() << "[Tunti35Config::sessionToken] Thread:" << QThread::currentThread();
    qDebug() << "[Tunti35Config::sessionToken] Main thread:" << QCoreApplication::instance()->thread();
    qDebug() << "[Tunti35Config::sessionToken] Creating ConfigHandler";
    
    try {
        ConfigHandler config;
        qDebug() << "[Tunti35Config::sessionToken] ConfigHandler created successfully";
        qDebug() << "[Tunti35Config::sessionToken] Getting value for key:" << KEY_SESSION_TOKEN;
        
        QVariant value = config.value(KEY_SESSION_TOKEN);
        qDebug() << "[Tunti35Config::sessionToken] Value retrieved, type:" << value.typeName();
        
        QString token = value.toString();
        qDebug() << "[Tunti35Config::sessionToken] Token retrieved, length:" << token.length();
        return token;
    } catch (const std::exception& e) {
        qDebug() << "[Tunti35Config::sessionToken] EXCEPTION:" << e.what();
        return QString();
    } catch (...) {
        qDebug() << "[Tunti35Config::sessionToken] UNKNOWN EXCEPTION";
        return QString();
    }
}

void Tunti35Config::setSessionToken(const QString& token)
{
    qDebug() << "[Tunti35Config::setSessionToken] Setting token, length:" << token.length();
    ConfigHandler config;
    config.setValue(KEY_SESSION_TOKEN, token);
    qDebug() << "[Tunti35Config::setSessionToken] Token set";
}

QString Tunti35Config::jwtToken()
{
    qDebug() << "[Tunti35Config::jwtToken] START";
    ConfigHandler config;
    QString token = config.value(KEY_JWT_TOKEN).toString();
    qDebug() << "[Tunti35Config::jwtToken] Token retrieved, length:" << token.length();
    return token;
}

void Tunti35Config::setJwtToken(const QString& token)
{
    qDebug() << "[Tunti35Config::setJwtToken] Setting token, length:" << token.length();
    ConfigHandler config;
    config.setValue(KEY_JWT_TOKEN, token);
    qDebug() << "[Tunti35Config::setJwtToken] Token set";
}

bool Tunti35Config::isDeviceRegistered()
{
    qDebug() << "[Tunti35Config::isDeviceRegistered] START";
    qDebug() << "[Tunti35Config::isDeviceRegistered] Calling sessionToken()";
    QString token = sessionToken();
    qDebug() << "[Tunti35Config::isDeviceRegistered] Got token, isEmpty:" << token.isEmpty();
    bool registered = !token.isEmpty();
    qDebug() << "[Tunti35Config::isDeviceRegistered] Returning:" << registered;
    return registered;
}
