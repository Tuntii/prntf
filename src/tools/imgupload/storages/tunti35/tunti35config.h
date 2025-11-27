// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2024 Flameshot Contributors

#pragma once

#include <QString>

class Tunti35Config
{
public:
    // Embedded API key (compile-time constant)
    static QString apiKey();
    
    // Device ID management
    static QString deviceId();
    static void setDeviceId(const QString& id);
    static QString generateDeviceId();
    
    // Session token management
    static QString sessionToken();
    static void setSessionToken(const QString& token);
    
    // JWT token management (optional)
    static QString jwtToken();
    static void setJwtToken(const QString& token);
    
    // Registration status
    static bool isDeviceRegistered();
    
private:
    // Configuration keys
    static const QString KEY_DEVICE_ID;
    static const QString KEY_SESSION_TOKEN;
    static const QString KEY_JWT_TOKEN;
    static const QString API_KEY_VALUE;
};
