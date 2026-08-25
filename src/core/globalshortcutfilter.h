// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#pragma once

#include <QObject>

#ifdef Q_OS_WIN

#include <QAbstractNativeEventFilter>
#include <QMap>
#include <QTimer>
#include <qt_windows.h>

class GlobalShortcutFilter
  : public QObject
  , public QAbstractNativeEventFilter
{
    Q_OBJECT
public:
    explicit GlobalShortcutFilter(QObject* parent = nullptr);
    ~GlobalShortcutFilter();

    bool nativeEventFilter(const QByteArray& eventType,
                           void* message,
                           qintptr* result);

    void reloadShortcuts();

    static LRESULT CALLBACK LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam);

signals:
    void printPressed();

private slots:
    void monitorSnippingTool();

private:
    void registerScreenshotShortcuts();
    void unregisterAllShortcuts();
    void killSnippingToolProcesses();
    void installKeyboardHook();
    void uninstallKeyboardHook();
    unsigned int nativeKeycode(int qtKey);

    struct HotkeyInfo {
        unsigned int vk;
        unsigned int modifiers;
    };

    QMap<int, HotkeyInfo> m_registeredHotkeys;
    QTimer* m_snippingToolMonitor;
    HHOOK m_keyboardHook;

    static GlobalShortcutFilter* s_instance;
};

#else // Q_OS_WIN

class QHotkey;

// Linux implementation: registers the configured screenshot shortcuts as
// system-wide hotkeys via QHotkey (X11). Emits printPressed() when one fires.
class GlobalShortcutFilter : public QObject
{
    Q_OBJECT
public:
    explicit GlobalShortcutFilter(QObject* parent = nullptr);
    ~GlobalShortcutFilter() override;

    void reloadShortcuts();

signals:
    void printPressed();

private:
    void registerScreenshotShortcuts();
    void unregisterAllShortcuts();

    QList<QHotkey*> m_hotkeys;
};

#endif // Q_OS_WIN
