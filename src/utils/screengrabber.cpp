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
#else
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QRandomGenerator>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>
#endif

ScreenGrabber::ScreenGrabber(QObject* parent)
  : QObject(parent)
{}

void ScreenGrabber::generalGrimScreenshot(bool& ok, QPixmap& res)
{
    // Not used on Windows
    ok = false;
}

#ifndef Q_OS_WIN
// NOTE: defined at global scope (not in the anonymous namespace below) so
// that the moc-generated definition of qt_metacall can link against it.
void PortalScreenshotResponse::handle(uint responseCode,
                                      const QVariantMap& results)
{
    if (responseCode == 0) {
        uri = results.value(QStringLiteral("uri")).toString();
    }
    emit received();
}

namespace {
// Detects the uniformly black images handed out by XWayland compositors
// (e.g. GNOME) when an X11 client tries to read the root window. A uniform
// near-black grab is treated as "no content"; anything with at least two
// distinct shades is considered real screen content.
bool pixmapLooksBlank(const QPixmap& pm)
{
    if (pm.isNull()) {
        return true;
    }
    QImage img = pm.toImage()
                   .convertToFormat(QImage::Format_Grayscale8)
                   .scaled(32,
                           32,
                           Qt::IgnoreAspectRatio,
                           Qt::SmoothTransformation);
    if (img.sizeInBytes() == 0) {
        return true;
    }
    const quint8 first = img.constBits()[0];
    if (first >= 16) {
        return false;
    }
    for (int i = 1; i < img.sizeInBytes(); ++i) {
        if (img.constBits()[i] != first) {
            return false;
        }
    }
    return true;
}

// Take a screenshot through the xdg-desktop-portal Screenshot interface.
// With interactive=false compositors may deny the request silently; with
// interactive=true they may show their own capture dialog.
bool requestPortalScreenshot(bool interactive, QPixmap& res)
{
    QDBusInterface screenshotIface(
      QStringLiteral("org.freedesktop.portal.Desktop"),
      QStringLiteral("/org/freedesktop/portal/desktop"),
      QStringLiteral("org.freedesktop.portal.Screenshot"),
      QDBusConnection::sessionBus());
    if (!screenshotIface.isValid()) {
        return false;
    }

    // Handle tokens must be alphanumeric/underscore
    QString handleToken = QStringLiteral("prntf_%1_%2")
                            .arg(QCoreApplication::applicationPid())
                            .arg(QRandomGenerator::global()->generate());

    QVariantMap options;
    options.insert(QStringLiteral("interactive"), interactive);
    options.insert(QStringLiteral("handle_token"), handleToken);

    QDBusReply<QDBusObjectPath> request =
      screenshotIface.call(QStringLiteral("Screenshot"),
                           QString(),
                           options);
    if (!request.isValid() || request.value().path().isEmpty()) {
        return false;
    }

    // The portal reports the outcome through a Response signal on the
    // request handle once the (possibly interactive) dialog closes
    PortalScreenshotResponse response;
    QEventLoop loop;
    QObject::connect(&response,
                     &PortalScreenshotResponse::received,
                     &loop,
                     &QEventLoop::quit);
    QTimer::singleShot(interactive ? 120000 : 30000,
                       &loop,
                       &QEventLoop::quit);

    if (!QDBusConnection::sessionBus().connect(
          QStringLiteral("org.freedesktop.portal.Desktop"),
          request.value().path(),
          QStringLiteral("org.freedesktop.portal.Request"),
          QStringLiteral("Response"),
          &response,
          SLOT(handle(uint, QVariantMap)))) {
        return false;
    }

    loop.exec();

    if (response.uri.isEmpty()) {
        return false;
    }

    res = QPixmap(QUrl(response.uri).toLocalFile());
    return !res.isNull();
}

// gnome-screenshot is allowlisted by GNOME Shell and captures silently;
// use it when it is available.
bool tryGnomeScreenshotBinary(QPixmap& res)
{
    const QString program =
      QStandardPaths::findExecutable(QStringLiteral("gnome-screenshot"));
    if (program.isEmpty()) {
        return false;
    }

    const QString tmpPath = QDir::tempPath() +
      QStringLiteral("/prntf-gs-%1.png").arg(QCoreApplication::applicationPid());

    QProcess proc;
    proc.start(program, { QStringLiteral("-f"), tmpPath });
    if (!proc.waitForFinished(10000) ||
        proc.exitStatus() != QProcess::NormalExit ||
        proc.exitCode() != 0) {
        QFile::remove(tmpPath);
        return false;
    }

    res = QPixmap(tmpPath);
    QFile::remove(tmpPath);
    return !res.isNull();
}

// Ordered attempts to obtain real screen content where a plain
// QScreen::grabWindow is known to be unreliable.
bool captureFallbackChain(QPixmap& shot)
{
    if (requestPortalScreenshot(false, shot) && !pixmapLooksBlank(shot)) {
        return true;
    }
    if (tryGnomeScreenshotBinary(shot)) {
        return true;
    }
    if (requestPortalScreenshot(true, shot) && !pixmapLooksBlank(shot)) {
        return true;
    }
    return false;
}

} // namespace

void ScreenGrabber::freeDesktopPortal(bool& ok, QPixmap& res)
{
    ok = requestPortalScreenshot(false, res);
}
#endif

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
    // In a native Wayland session QScreen::grabWindow cannot read the
    // screen at all, so go through the capture fallbacks first
#ifndef Q_OS_WIN
    if (QGuiApplication::platformName().startsWith(QLatin1String("wayland"))) {
        QPixmap fallbackShot;
        if (captureFallbackChain(fallbackShot)) {
            ok = true;
            return fallbackShot;
        }
    }
#endif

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
#ifndef Q_OS_WIN
        AbstractLogger::error()
          << QStringLiteral(
               "Screen capture is not available: the compositor does not "
               "allow reading the screen and no fallback succeeded. "
               "Installing 'gnome-screenshot' enables silent captures on "
               "GNOME Wayland.");
#endif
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

#ifndef Q_OS_WIN
    // XWayland compositors such as GNOME hand out a uniformly black root
    // window; detect that and fall back to portal-based capture
    if (!pixmapLooksBlank(result)) {
        return result;
    }

    QPixmap fallbackShot;
    if (captureFallbackChain(fallbackShot)) {
        ok = true;
        return fallbackShot;
    }

    AbstractLogger::error()
      << QStringLiteral(
           "The captured image was empty: the compositor does not allow "
           "reading the screen and no capture fallback succeeded. "
           "Installing 'gnome-screenshot' enables silent captures on "
           "GNOME Wayland.");
    ok = false;
#endif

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
