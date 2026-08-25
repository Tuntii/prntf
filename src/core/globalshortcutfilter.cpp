// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#include "globalshortcutfilter.h"
#include "src/core/flameshot.h"
#include "src/utils/confighandler.h"
#include <QKeySequence>
#include <QTimer>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <tlhelp32.h>
#include <tlhelp32.h>

GlobalShortcutFilter* GlobalShortcutFilter::s_instance = nullptr;

GlobalShortcutFilter::GlobalShortcutFilter(QObject* parent)
  : QObject(parent)
  , m_snippingToolMonitor(new QTimer(this))
  , m_keyboardHook(nullptr)
{
    s_instance = this;
    
    // Kill any running Snipping Tool processes at startup
    killSnippingToolProcesses();
    
    // Install low-level keyboard hook to intercept Win+Shift+S
    installKeyboardHook();
    
    // Register configurable screenshot shortcuts (for other keys like Print)
    registerScreenshotShortcuts();
    
    // Set up timer for temporary monitoring (only runs when triggered)
    m_snippingToolMonitor->setSingleShot(false);
    connect(m_snippingToolMonitor, &QTimer::timeout, this, &GlobalShortcutFilter::monitorSnippingTool);
    // Don't start the timer yet - it will be started when Win+Shift+S is pressed
}

GlobalShortcutFilter::~GlobalShortcutFilter()
{
    uninstallKeyboardHook();
    unregisterAllShortcuts();
    s_instance = nullptr;
}

void GlobalShortcutFilter::installKeyboardHook()
{
    m_keyboardHook = SetWindowsHookExW(WH_KEYBOARD_LL, LowLevelKeyboardProc, GetModuleHandle(NULL), 0);
}

void GlobalShortcutFilter::uninstallKeyboardHook()
{
    if (m_keyboardHook) {
        UnhookWindowsHookEx(m_keyboardHook);
        m_keyboardHook = nullptr;
    }
}

LRESULT CALLBACK GlobalShortcutFilter::LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    if (nCode == HC_ACTION && s_instance) {
        KBDLLHOOKSTRUCT* pKeyboard = (KBDLLHOOKSTRUCT*)lParam;
        
        // Check for key down events
        if (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) {
            bool winPressed = (GetAsyncKeyState(VK_LWIN) & 0x8000) || (GetAsyncKeyState(VK_RWIN) & 0x8000);
            bool shiftPressed = (GetAsyncKeyState(VK_SHIFT) & 0x8000);
            bool sPressed = (pKeyboard->vkCode == 'S');
            
            // Intercept Win+Shift+S
            if (winPressed && shiftPressed && sPressed) {
                // Start monitoring for Snipping Tool for 500ms
                s_instance->m_snippingToolMonitor->start(50); // Check every 50ms
                QTimer::singleShot(500, s_instance, [=]() {
                    s_instance->m_snippingToolMonitor->stop();
                });
                
                emit s_instance->printPressed();
                return 1; // Block the key event from reaching Windows
            }
        }
    }
    
    return CallNextHookEx(NULL, nCode, wParam, lParam);
}

void GlobalShortcutFilter::monitorSnippingTool()
{
    // Continuously kill Snipping Tool processes if they appear
    killSnippingToolProcesses();
}

void GlobalShortcutFilter::killSnippingToolProcesses()
{
    // Kill SnippingTool.exe and ScreenClippingHost.exe without showing console
    const wchar_t* processNames[] = {
        L"SnippingTool.exe",
        L"ScreenClippingHost.exe",
        L"SnipAndSketch.exe"
    };
    
    for (const wchar_t* processName : processNames) {
        HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (hSnapshot == INVALID_HANDLE_VALUE) {
            continue;
        }
        
        PROCESSENTRY32W pe32;
        pe32.dwSize = sizeof(PROCESSENTRY32W);
        
        if (Process32FirstW(hSnapshot, &pe32)) {
            do {
                if (_wcsicmp(pe32.szExeFile, processName) == 0) {
                    HANDLE hProcess = OpenProcess(PROCESS_TERMINATE, FALSE, pe32.th32ProcessID);
                    if (hProcess != NULL) {
                        TerminateProcess(hProcess, 0);
                        CloseHandle(hProcess);
                    }
                }
            } while (Process32NextW(hSnapshot, &pe32));
        }
        
        CloseHandle(hSnapshot);
    }
}

void GlobalShortcutFilter::unregisterAllShortcuts()
{
    // Unregister all previously registered hotkeys
    for (auto it = m_registeredHotkeys.begin(); it != m_registeredHotkeys.end(); ++it) {
        UnregisterHotKey(NULL, it.key());
    }
    m_registeredHotkeys.clear();
}

void GlobalShortcutFilter::reloadShortcuts()
{
    // Unregister old shortcuts and register new ones
    unregisterAllShortcuts();
    registerScreenshotShortcuts();
}

void GlobalShortcutFilter::registerScreenshotShortcuts()
{
    // Get configured shortcuts (comma-separated)
    QString shortcutsStr = ConfigHandler().shortcut("TAKE_SCREENSHOT");
    if (shortcutsStr.isEmpty()) {
        shortcutsStr = "Print"; // Default - only Print key works reliably
    }
    
    QStringList shortcuts = shortcutsStr.split(",", Qt::SkipEmptyParts);
    int hotkeyId = 1;
    
    for (const QString& shortcut : shortcuts) {
        QString trimmed = shortcut.trimmed();
        QKeySequence keySeq(trimmed);
        
        if (keySeq.isEmpty()) {
            continue;
        }
        
        // Parse the key sequence to get virtual key and modifiers
        int key = keySeq[0].key();
        Qt::KeyboardModifiers mods = keySeq[0].keyboardModifiers();
        
        UINT winMods = MOD_NOREPEAT;
        if (mods & Qt::ShiftModifier) winMods |= MOD_SHIFT;
        if (mods & Qt::ControlModifier) winMods |= MOD_CONTROL;
        if (mods & Qt::AltModifier) winMods |= MOD_ALT;
        if (mods & Qt::MetaModifier) winMods |= MOD_WIN;
        
        // Convert Qt key to Windows virtual key
        UINT vk = nativeKeycode(key);
        
        if (vk != 0 && RegisterHotKey(NULL, hotkeyId, winMods, vk)) {
            m_registeredHotkeys[hotkeyId] = {vk, winMods};
            hotkeyId++;
        }
    }
}

UINT GlobalShortcutFilter::nativeKeycode(int qtKey)
{
    // Convert Qt key codes to Windows virtual key codes
    switch (qtKey) {
        case Qt::Key_Print: return VK_SNAPSHOT;
        case Qt::Key_S: return 'S';
        case Qt::Key_A: return 'A';
        case Qt::Key_C: return 'C';
        case Qt::Key_V: return 'V';
        case Qt::Key_X: return 'X';
        case Qt::Key_Z: return 'Z';
        case Qt::Key_F1: return VK_F1;
        case Qt::Key_F2: return VK_F2;
        case Qt::Key_F3: return VK_F3;
        case Qt::Key_F4: return VK_F4;
        case Qt::Key_F5: return VK_F5;
        case Qt::Key_F6: return VK_F6;
        case Qt::Key_F7: return VK_F7;
        case Qt::Key_F8: return VK_F8;
        case Qt::Key_F9: return VK_F9;
        case Qt::Key_F10: return VK_F10;
        case Qt::Key_F11: return VK_F11;
        case Qt::Key_F12: return VK_F12;
        default:
            // For letter keys, Qt key code matches ASCII
            if (qtKey >= Qt::Key_A && qtKey <= Qt::Key_Z) {
                return qtKey;
            }
            return 0;
    }
}

bool GlobalShortcutFilter::nativeEventFilter(const QByteArray& eventType,
                                             void* message,
                                             qintptr* result)
{
    Q_UNUSED(eventType)
    Q_UNUSED(result)

    MSG* msg = static_cast<MSG*>(message);
    if (msg->message == WM_HOTKEY) {
        int hotkeyId = msg->wParam;

        // Check if this is one of our registered screenshot hotkeys
        if (m_registeredHotkeys.contains(hotkeyId)) {
            emit printPressed();
            return true;
        }
    }
    return false;
}

#else // Q_OS_WIN

#include <QHotkey>

GlobalShortcutFilter::GlobalShortcutFilter(QObject* parent)
  : QObject(parent)
{
    registerScreenshotShortcuts();
}

GlobalShortcutFilter::~GlobalShortcutFilter()
{
    unregisterAllShortcuts();
}

void GlobalShortcutFilter::reloadShortcuts()
{
    unregisterAllShortcuts();
    registerScreenshotShortcuts();
}

void GlobalShortcutFilter::registerScreenshotShortcuts()
{
    // Get configured shortcuts (comma-separated), same convention as Windows
    QString shortcutsStr = ConfigHandler().shortcut("TAKE_SCREENSHOT");
    if (shortcutsStr.isEmpty()) {
        shortcutsStr = QStringLiteral("Print");
    }

    for (const QString& shortcut : shortcutsStr.split(",", Qt::SkipEmptyParts)) {
        QKeySequence keySeq(shortcut.trimmed());
        if (keySeq.isEmpty()) {
            continue;
        }

        auto* hotkey = new QHotkey(keySeq, true, this);
        if (!hotkey->isRegistered()) {
            delete hotkey;
            continue;
        }

        connect(hotkey, &QHotkey::activated, this, [this]() {
            emit printPressed();
        });
        m_hotkeys.append(hotkey);
    }
}

void GlobalShortcutFilter::unregisterAllShortcuts()
{
    for (QHotkey* hotkey : m_hotkeys) {
        hotkey->setRegistered(false);
        delete hotkey;
    }
    m_hotkeys.clear();
}

#endif // Q_OS_WIN
