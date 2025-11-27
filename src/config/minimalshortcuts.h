// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2024 Flameshot Contributors

#pragma once

#include <QWidget>
#include <QMap>

class QTableWidget;
class QPushButton;

class MinimalShortcuts : public QWidget
{
    Q_OBJECT
public:
    explicit MinimalShortcuts(QWidget* parent = nullptr);

private slots:
    void resetToDefaults();
    void editShortcut(int row, int column);

private:
    void setupUI();
    void loadShortcuts();
    
    QTableWidget* m_table;
    QPushButton* m_resetButton;
    
    struct ShortcutInfo {
        QString key;
        QString name;
        QString defaultValue;
    };
    
    QList<ShortcutInfo> m_shortcuts;
};
