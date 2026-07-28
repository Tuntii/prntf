// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2024 Flameshot Contributors

#pragma once

#include <QWidget>

class QCheckBox;
class QLineEdit;
class QSpinBox;

class MinimalGeneralConf : public QWidget
{
    Q_OBJECT
public:
    explicit MinimalGeneralConf(QWidget* parent = nullptr);

private slots:
    void changeSavePath();
    void checkForUpdates();

private:
    QLineEdit* m_savePath;
    QCheckBox* m_savePathFixed;
    QCheckBox* m_showDesktopNotification;
    QCheckBox* m_autostart;
    QSpinBox* m_undoLimit;
};
