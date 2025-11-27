// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#include "capturebutton.h"
#include "src/utils/colorutils.h"
#include "src/utils/confighandler.h"
#include "src/utils/globalvalues.h"
#include <QGraphicsDropShadowEffect>

CaptureButton::CaptureButton(QWidget* parent)
  : QPushButton(parent)
{
    init();
}

CaptureButton::CaptureButton(const QString& text, QWidget* parent)
  : QPushButton(text, parent)
{
    init();
}

CaptureButton::CaptureButton(const QIcon& icon,
                             const QString& text,
                             QWidget* parent)
  : QPushButton(icon, text, parent)
{
    init();
}

void CaptureButton::init()
{
    setCursor(Qt::ArrowCursor);
    setFocusPolicy(Qt::NoFocus);

    auto* dsEffect = new QGraphicsDropShadowEffect(this);
    dsEffect->setBlurRadius(5);
    dsEffect->setOffset(0);
    dsEffect->setColor(QColor(Qt::black));

    setGraphicsEffect(dsEffect);
}

QString CaptureButton::globalStyleSheet()
{
    return CaptureButton(nullptr).styleSheet();
}

QString CaptureButton::styleSheet() const
{
    // Dark theme colors for minimal UI redesign
    QString surfaceColor = "#0d1323";
    QString primaryColor = "#5c7cfa";
    QString primarySoftColor = "rgba(92, 124, 250, 0.18)";
    QString borderColor = "#1f2a44";
    QString textColor = "#e4e6eb";
    
    QString baseSheet = "CaptureButton { "
                        "border: 1px solid %5;"
                        "padding: 3px 8px;"
                        "background-color: %1; "
                        "color: %4; }"
                        "CaptureToolButton { "
                        "border-radius: %3;"
                        "border: 1px solid %5;"
                        "background-color: %1;"
                        "padding: 0; }"
                        "CaptureButton:hover, CaptureToolButton:hover { "
                        "background-color: %6; "
                        "border-color: %2; }"
                        "CaptureButton:pressed, CaptureToolButton:pressed, "
                        "CaptureButton:checked, CaptureToolButton:checked { "
                        "background-color: %2; "
                        "border-color: %2; }";
    
    return baseSheet.arg(surfaceColor,
                         primaryColor,
                         QString::number(GlobalValues::buttonBaseSize() / 2),
                         textColor,
                         borderColor,
                         primarySoftColor);
}

void CaptureButton::setColor(const QColor& c)
{
    m_mainColor = c;
    setStyleSheet(styleSheet());
}

QColor CaptureButton::m_mainColor;
