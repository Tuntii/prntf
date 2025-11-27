// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2024 Flameshot Contributors

#include "tunti35sharedialog.h"
#include "src/core/flameshotdaemon.h"
#include "src/utils/globalvalues.h"
#include <QApplication>
#include <QClipboard>
#include <QDesktopServices>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScreen>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

Tunti35ShareDialog::Tunti35ShareDialog(const QPixmap& screenshot,
                                       const QString& shareUrl,
                                       QWidget* parent)
  : QDialog(parent)
  , m_screenshot(screenshot)
  , m_shareUrl(shareUrl)
{
    setupUI();
    applyDarkTheme();
    
    // Center on screen
    QRect position = frameGeometry();
    QScreen* screen = QGuiApplication::primaryScreen();
    if (screen) {
        position.moveCenter(screen->availableGeometry().center());
        move(position.topLeft());
    }
}

void Tunti35ShareDialog::setupUI()
{
    setWindowTitle(tr("Share Screenshot"));
    setWindowIcon(QIcon(GlobalValues::iconPath()));
    setModal(true);
    setMinimumWidth(600);
    
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(16);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    
    // Thumbnail at top
    m_thumbnailLabel = new QLabel(this);
    QPixmap thumbnail = m_screenshot.scaled(560, 300, 
                                           Qt::KeepAspectRatio, 
                                           Qt::SmoothTransformation);
    m_thumbnailLabel->setPixmap(thumbnail);
    m_thumbnailLabel->setAlignment(Qt::AlignCenter);
    m_thumbnailLabel->setStyleSheet(
        "QLabel { "
        "  border: 1px solid #1f2a44; "
        "  border-radius: 4px; "
        "  padding: 8px; "
        "  background-color: #141c31; "
        "}"
    );
    mainLayout->addWidget(m_thumbnailLabel);
    
    // Bottom section: Link on left, buttons on right
    auto* bottomLayout = new QHBoxLayout();
    bottomLayout->setSpacing(12);
    bottomLayout->setAlignment(Qt::AlignVCenter);
    
    // Link text field on the left
    m_urlLineEdit = new QLineEdit(m_shareUrl, this);
    m_urlLineEdit->setReadOnly(true);
    m_urlLineEdit->selectAll();
    m_urlLineEdit->setMinimumWidth(300);
    m_urlLineEdit->setFixedHeight(40);
    bottomLayout->addWidget(m_urlLineEdit, 1); // stretch factor 1
    
    // Buttons on the right - match height of URL box
    m_openBrowserButton = new QPushButton(tr("Open"), this);
    m_openBrowserButton->setMinimumWidth(80);
    m_openBrowserButton->setFixedHeight(40);
    connect(m_openBrowserButton, &QPushButton::clicked, this, &Tunti35ShareDialog::openInBrowser);
    bottomLayout->addWidget(m_openBrowserButton);
    
    m_copyLinkButton = new QPushButton(tr("Copy"), this);
    m_copyLinkButton->setMinimumWidth(80);
    m_copyLinkButton->setFixedHeight(40);
    connect(m_copyLinkButton, &QPushButton::clicked, this, &Tunti35ShareDialog::copyLink);
    bottomLayout->addWidget(m_copyLinkButton);
    
    mainLayout->addLayout(bottomLayout);
    
    // Status label - hidden by default, no extra space
    m_statusLabel = new QLabel(this);
    m_statusLabel->setAlignment(Qt::AlignCenter);
    m_statusLabel->setStyleSheet("QLabel { color: #5c7cfa; }");
    m_statusLabel->setFixedHeight(0);
    m_statusLabel->setVisible(false);
    mainLayout->addWidget(m_statusLabel);
}

void Tunti35ShareDialog::applyDarkTheme()
{
    QString styleSheet = 
        "QDialog { "
        "  background-color: #0d1323; "
        "  color: #e4e6eb; "
        "} "
        "QLabel { "
        "  color: #e4e6eb; "
        "} "
        "QLineEdit { "
        "  background-color: #141c31; "
        "  color: #e4e6eb; "
        "  border: 1px solid #1f2a44; "
        "  border-radius: 4px; "
        "  padding: 0px 8px; "
        "  selection-background-color: #5c7cfa; "
        "} "
        "QLineEdit:focus { "
        "  border-color: #5c7cfa; "
        "} "
        "QPushButton { "
        "  background-color: #0d1323; "
        "  color: #e4e6eb; "
        "  border: 1px solid #1f2a44; "
        "  border-radius: 4px; "
        "  padding: 0px 16px; "
        "} "
        "QPushButton:hover { "
        "  background-color: rgba(92, 124, 250, 0.18); "
        "  border-color: #5c7cfa; "
        "} "
        "QPushButton:pressed { "
        "  background-color: #5c7cfa; "
        "  border-color: #5c7cfa; "
        "}";
    
    setStyleSheet(styleSheet);
}

void Tunti35ShareDialog::copyLink()
{
    QApplication::clipboard()->setText(m_shareUrl);
    m_statusLabel->setText(tr("✓ Link copied to clipboard"));
    
    // Close dialog immediately
    close();
}

void Tunti35ShareDialog::openInBrowser()
{
    bool success = QDesktopServices::openUrl(QUrl(m_shareUrl));
    if (success) {
        m_statusLabel->setText(tr("✓ Opened in browser"));
        // Close dialog immediately
        close();
    } else {
        m_statusLabel->setText(tr("✗ Failed to open browser"));
        m_statusLabel->setStyleSheet("QLabel { color: #fa5c7c; }");
    }
}

void Tunti35ShareDialog::copyImage()
{
    FlameshotDaemon::copyToClipboard(m_screenshot);
    m_statusLabel->setText(tr("✓ Image copied to clipboard"));
    
    // Clear status after 2 seconds
    QTimer::singleShot(2000, this, [this]() {
        m_statusLabel->clear();
    });
}
