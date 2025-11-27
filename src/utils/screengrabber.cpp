// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#include "screengrabber.h"
#include "abstractlogger.h"
#include "src/core/qguiappcurrentscreen.h"
#include "src/utils/confighandler.h"
#include "src/utils/filenamehandler.h"
#include "src/utils/systemnotification.h"
#include <QApplication>
#include <QGuiApplication>
#include <QPainter>
#include <QPixmap>
#include <QProcess>
#include <QScreen>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

ScreenGrabber::ScreenGrabber(QObject* parent)
  : QObject(parent)
{}

void ScreenGrabber::generalGrimScreenshot(bool& ok, QPixmap& res)
{
    // Not used on Windows
    ok = false;
}

void ScreenGrabber::freeDesktopPortal(bool& ok, QPixmap& res)
{
    // Not used on Windows
    ok = false;
}

QPixmap ScreenGrabber::grabEntireDesktop(bool& ok)
{
    ok = true;
    
#ifdef Q_OS_WIN
    // Windows-specific: Use GDI to capture at actual physical resolution
    // This bypasses Qt's DPI scaling issues
    int x = GetSystemMetrics(SM_XVIRTUALSCREEN);
    int y = GetSystemMetrics(SM_YVIRTUALSCREEN);
    int width = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    int height = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    
    HDC screenDC = GetDC(nullptr);
    HDC memDC = CreateCompatibleDC(screenDC);
    HBITMAP bitmap = CreateCompatibleBitmap(screenDC, width, height);
    HBITMAP oldBitmap = (HBITMAP)SelectObject(memDC, bitmap);
    
    BitBlt(memDC, 0, 0, width, height, screenDC, x, y, SRCCOPY);
    
    QPixmap result = QPixmap::fromImage(QImage::fromHBITMAP(bitmap));
    result.setDevicePixelRatio(1.0);
    
    SelectObject(memDC, oldBitmap);
    DeleteObject(bitmap);
    DeleteDC(memDC);
    ReleaseDC(nullptr, screenDC);
    
    if (result.isNull()) {
        ok = false;
    }
    
    return result;
#else
    // Non-Windows: Use Qt's screen grabbing
    QList<QScreen*> screens = QGuiApplication::screens();
    if (screens.isEmpty()) {
        ok = false;
        return QPixmap();
    }
    
    QList<QPixmap> screenPixmaps;
    QList<QPoint> screenPositions;
    
    for (QScreen* screen : screens) {
        QPixmap screenPixmap = screen->grabWindow(0);
        if (screenPixmap.isNull()) {
            continue;
        }
        
        screenPixmaps.append(screenPixmap);
        QRect geom = screen->geometry();
        screenPositions.append(geom.topLeft());
    }
    
    if (screenPixmaps.isEmpty()) {
        ok = false;
        return QPixmap();
    }
    
    int minX = screenPositions[0].x();
    int minY = screenPositions[0].y();
    int maxX = minX + screenPixmaps[0].width();
    int maxY = minY + screenPixmaps[0].height();
    
    for (int i = 1; i < screenPositions.size(); ++i) {
        minX = qMin(minX, screenPositions[i].x());
        minY = qMin(minY, screenPositions[i].y());
        maxX = qMax(maxX, screenPositions[i].x() + screenPixmaps[i].width());
        maxY = qMax(maxY, screenPositions[i].y() + screenPixmaps[i].height());
    }
    
    int resultWidth = maxX - minX;
    int resultHeight = maxY - minY;
    
    QPixmap result(resultWidth, resultHeight);
    result.setDevicePixelRatio(1.0);
    result.fill(Qt::black);
    
    QPainter painter(&result);
    
    for (int i = 0; i < screenPixmaps.size(); ++i) {
        QPoint offset(screenPositions[i].x() - minX, screenPositions[i].y() - minY);
        painter.drawPixmap(offset, screenPixmaps[i]);
    }
    
    painter.end();
    
    return result;
#endif
}

QRect ScreenGrabber::screenGeometry(QScreen* screen)
{
    QRect geometry;
    QPoint topLeft(0, 0);
    for (QScreen* const screen : QGuiApplication::screens()) {
        QPoint topLeftScreen = screen->geometry().topLeft();
        if (topLeft.x() > topLeftScreen.x() ||
            topLeft.y() > topLeftScreen.y()) {
            topLeft = topLeftScreen;
        }
    }
    geometry = screen->geometry();
    geometry.moveTo(geometry.topLeft() - topLeft);
    return geometry;
}

QPixmap ScreenGrabber::grabScreen(QScreen* screen, bool& ok)
{
    ok = true;
    
    // Windows multi-monitor workaround: Grab the entire desktop and crop to the screen
    // This is more reliable than trying to grab a specific region with coordinates
    QPixmap fullDesktop = grabEntireDesktop(ok);
    if (!ok || fullDesktop.isNull()) {
        return QPixmap();
    }
    
    // Get the screen's geometry relative to the virtual desktop
    QRect screenGeom = screenGeometry(screen);
    
    // Crop the full desktop to just this screen
    return fullDesktop.copy(screenGeom);
}

QRect ScreenGrabber::desktopGeometry()
{
    QRect geometry;

    for (QScreen* const screen : QGuiApplication::screens()) {
        QRect scrRect = screen->geometry();
        // Qt6 fix: Don't divide by devicePixelRatio for multi-monitor setups
        // This was causing coordinate offset issues in dual monitor
        // configurations
        // But it still has a screen position in real pixels, not logical ones
        qreal dpr = screen->devicePixelRatio();
        scrRect.moveTo(QPointF(scrRect.x() / dpr, scrRect.y() / dpr).toPoint());
        geometry = geometry.united(scrRect);
    }
    return geometry;
}

QRect ScreenGrabber::logicalDesktopGeometry()
{
    QRect geometry;
    for (QScreen* const screen : QGuiApplication::screens()) {
        QRect scrRect = screen->geometry();
        scrRect.moveTo(scrRect.x(), scrRect.y());
        geometry = geometry.united(scrRect);
    }
    return geometry;
}
