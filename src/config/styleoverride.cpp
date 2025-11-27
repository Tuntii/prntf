// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2020 Jeremy Borgman <borgman.jeremy@pm.me>
//
// Created by jeremy on 9/24/20.

#include "styleoverride.h"
#include <QApplication>
#include <QFile>
#include <QDebug>

int StyleOverride::styleHint(StyleHint hint,
                             const QStyleOption* option,
                             const QWidget* widget,
                             QStyleHintReturn* returnData) const
{
    if (hint == SH_ToolTip_WakeUpDelay) {
        return 600;
    } else {
        return baseStyle()->styleHint(hint, option, widget, returnData);
    }
}

void StyleOverride::loadDarkTheme()
{
    QFile styleFile(":/styles/darktheme.qss");
    
    if (!styleFile.open(QFile::ReadOnly | QFile::Text)) {
        qWarning() << "Failed to load dark theme stylesheet:" << styleFile.errorString();
        qWarning() << "Falling back to default style";
        return;
    }
    
    QString styleSheet = QString::fromUtf8(styleFile.readAll());
    styleFile.close();
    
    if (styleSheet.isEmpty()) {
        qWarning() << "Dark theme stylesheet is empty";
        return;
    }
    
    qApp->setStyleSheet(styleSheet);
    qDebug() << "Dark theme stylesheet loaded successfully";
}
