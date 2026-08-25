#include "trayicon.h"

#include "src/core/flameshot.h"
#include "src/core/flameshotdaemon.h"
#include "src/tools/imgupload/storages/tunti35/tunti35config.h"
#include "src/utils/globalvalues.h"
#include "src/widgets/tunti35logindialog.h"

#include "src/utils/confighandler.h"
#include <QApplication>
#include <QMenu>
#include <QTimer>
#include <QUrl>
#include <QVersionNumber>

#if defined(Q_OS_MACOS)
#include <QOperatingSystemVersion>
#endif

TrayIcon::TrayIcon(QObject* parent)
  : QSystemTrayIcon(parent)
{
    initMenu();

    setToolTip(QStringLiteral("Prntf"));
#if defined(Q_OS_MACOS)
    // Because of the following issues on MacOS "Catalina":
    // https://bugreports.qt.io/browse/QTBUG-86393
    // https://developer.apple.com/forums/thread/126072
    auto currentMacOsVersion = QOperatingSystemVersion::current();
    if (currentMacOsVersion >= QOperatingSystemVersion::MacOSBigSur) {
        setContextMenu(m_menu);
    }
#else
    setContextMenu(m_menu);
#endif
#if defined(Q_OS_WIN)
    QIcon icon =
      QIcon::fromTheme("flameshot-tray", QIcon(GlobalValues::trayIconPath()));
#else
    // Prefer the installed prntf-tray theme icon (monochrome variant fits
    // indicator areas such as the GNOME top bar); fall back to the bundled
    // resource icon when no icon theme provides it.
    QIcon icon;
    if (QIcon::hasThemeIcon(QStringLiteral("prntf-tray"))) {
        icon = QIcon::fromTheme(QStringLiteral("prntf-tray"));
    } else {
        icon = QIcon(GlobalValues::trayIconPath());
    }
#endif

#if defined(Q_OS_MACOS)
    if (currentMacOsVersion >= QOperatingSystemVersion::MacOSBigSur) {
        icon.setIsMask(true);
    }
#endif

    setIcon(icon);

#if defined(Q_OS_MACOS)
    if (currentMacOsVersion < QOperatingSystemVersion::MacOSBigSur) {
        // Because of the following issues on MacOS "Catalina":
        // https://bugreports.qt.io/browse/QTBUG-86393
        // https://developer.apple.com/forums/thread/126072
        auto trayIconActivated = [this](QSystemTrayIcon::ActivationReason r) {
            if (m_menu->isVisible()) {
                m_menu->hide();
            } else {
                m_menu->popup(QCursor::pos());
            }
        };
        connect(this, &QSystemTrayIcon::activated, this, trayIconActivated);
    }
#else
    connect(this, &TrayIcon::activated, this, [this](ActivationReason r) {
        if (r == Trigger) {
            startGuiCapture();
        }
    });
#endif

#ifdef Q_OS_WIN
    // Ensure proper removal of tray icon when program quits on Windows.
    connect(qApp, &QCoreApplication::aboutToQuit, this, &TrayIcon::hide);
#endif

    show(); // TODO needed?

    if (ConfigHandler().showStartupLaunchMessage()) {
        showMessage(
          "Prntf",
          QObject::tr(
            "Hello, I'm here! Click icon in the tray to take a screenshot or "
            "click with a right button to see more options."),
          icon,
          3000);
    }

    connect(ConfigHandler::getInstance(),
            &ConfigHandler::fileChanged,
            this,
            [this]() { updateCaptureActionShortcut(); });
}

TrayIcon::~TrayIcon()
{
    delete m_menu;
}

#if !defined(DISABLE_UPDATE_CHECKER)
QAction* TrayIcon::appUpdates()
{
    return m_appUpdates;
}
#endif

void TrayIcon::initMenu()
{
    m_menu = new QMenu();

    // Apply dark theme styling to menu
    m_menu->setStyleSheet(
        "QMenu {"
        "    background-color: #0d1323;"
        "    color: #e4e6eb;"
        "    border: 1px solid #273352;"
        "    padding: 4px;"
        "}"
        "QMenu::item {"
        "    padding: 6px 24px 6px 12px;"
        "    border-radius: 3px;"
        "}"
        "QMenu::item:selected {"
        "    background-color: rgba(92, 124, 250, 0.18);"
        "}"
        "QMenu::separator {"
        "    height: 1px;"
        "    background-color: #1f2a44;"
        "    margin: 4px 8px;"
        "}"
    );

    // Essential action: Capture Screenshot
    m_captureAction = new QAction(tr("&Capture Screenshot"), this);

    updateCaptureActionShortcut();

    connect(m_captureAction, &QAction::triggered, this, [this]() {
#if defined(Q_OS_MACOS)
        auto currentMacOsVersion = QOperatingSystemVersion::current();
        if (currentMacOsVersion >= QOperatingSystemVersion::MacOSBigSur) {
            startGuiCapture();
        } else {
            // It seems it is not relevant for MacOS BigSur (Wait 400 ms to hide
            // the QMenu)
            QTimer::singleShot(400, this, [this]() { startGuiCapture(); });
        }
#else
    // Wait 400 ms to hide the QMenu
    QTimer::singleShot(400, this, [this]() {
        startGuiCapture();
    });
#endif
    });

    // Essential action: Configuration
    auto* configAction = new QAction(tr("&Configuration"), this);
    connect(configAction,
            &QAction::triggered,
            Flameshot::instance(),
            &Flameshot::config);

    // prn.tf Login/Logout action
    m_loginAction = new QAction(tr("Login to prn.tf"), this);
    updateLoginAction(); // Set initial text based on login status
    connect(m_loginAction, &QAction::triggered, this, &TrayIcon::handleLoginAction);

    // Essential action: Exit
    QAction* quitAction = new QAction(tr("&Exit"), this);
    connect(quitAction, &QAction::triggered, qApp, &QCoreApplication::quit);

    // Build minimal menu with only essential actions
    m_menu->addAction(m_captureAction);
    m_menu->addSeparator();
    m_menu->addAction(m_loginAction);
    m_menu->addAction(configAction);

#if !defined(DISABLE_UPDATE_CHECKER)
    // Update available action (hidden by default)
    m_appUpdates = new QAction(tr("Update Available"), this);
    m_appUpdates->setVisible(false);
    connect(m_appUpdates, &QAction::triggered, []() {
        FlameshotDaemon::instance()->checkForUpdates();
    });
    m_menu->addAction(m_appUpdates);
#endif

    m_menu->addSeparator();
    m_menu->addAction(quitAction);
}

void TrayIcon::updateCaptureActionShortcut()
{
#if defined(Q_OS_MACOS)
    if (!m_captureAction) {
        return;
    }

    QString shortcut = ConfigHandler().shortcut("TAKE_SCREENSHOT");
    m_captureAction->setShortcut(QKeySequence(shortcut));
#endif
}

#if !defined(DISABLE_UPDATE_CHECKER)
void TrayIcon::enableCheckUpdatesAction(bool enable)
{
    if (m_appUpdates != nullptr) {
        m_appUpdates->setVisible(enable);
        m_appUpdates->setEnabled(enable);
    }
}
#endif

void TrayIcon::startGuiCapture()
{
    auto* widget = Flameshot::instance()->gui();
#if !defined(DISABLE_UPDATE_CHECKER)
    FlameshotDaemon::instance()->showUpdateNotificationIfAvailable(widget);
#endif
}

void TrayIcon::showLoginDialog()
{
    auto* loginDialog = new Tunti35LoginDialog();
    loginDialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(loginDialog, &QDialog::accepted, this, &TrayIcon::updateLoginAction);
    loginDialog->exec();
}

void TrayIcon::handleLoginAction()
{
    QString jwtToken = Tunti35Config::jwtToken();
    
    if (jwtToken.isEmpty()) {
        // Not logged in, show login dialog
        showLoginDialog();
    } else {
        // Logged in, logout
        Tunti35Config::setJwtToken("");
        updateLoginAction();
    }
}

void TrayIcon::updateLoginAction()
{
    QString jwtToken = Tunti35Config::jwtToken();
    
    if (jwtToken.isEmpty()) {
        m_loginAction->setText(tr("Login to prn.tf"));
    } else {
        m_loginAction->setText(tr("Logout from prn.tf"));
    }
}
