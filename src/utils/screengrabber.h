// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#pragma once

#include "src/utils/desktopinfo.h"
#include <QObject>
#include <QScreen>
#include <QVariantMap>

#ifndef Q_OS_WIN
// Receives the asynchronous Response of an xdg-desktop-portal Screenshot
// request. QDBusConnection only supports string-based slot connections,
// hence this shim.
class PortalScreenshotResponse : public QObject
{
    Q_OBJECT
public:
    QString uri;

public slots:
    void handle(uint responseCode, const QVariantMap& results);

signals:
    void received();
};
#endif

class ScreenGrabber : public QObject
{
    Q_OBJECT
public:
    explicit ScreenGrabber(QObject* parent = nullptr);
    QPixmap grabEntireDesktop(bool& ok);
    QRect screenGeometry(QScreen* screen);
    QPixmap grabScreen(QScreen* screenNumber, bool& ok);
    void freeDesktopPortal(bool& ok, QPixmap& res);
    void generalGrimScreenshot(bool& ok, QPixmap& res);
    QRect desktopGeometry();
    QRect logicalDesktopGeometry();

private:
    DesktopInfo m_info;
};
