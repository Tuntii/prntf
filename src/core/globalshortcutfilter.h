// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#pragma once

#include <QAbstractNativeEventFilter>
#include <QObject>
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
