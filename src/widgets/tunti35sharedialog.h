// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2024 Flameshot Contributors

#pragma once

#include <QDialog>
#include <QPixmap>

class QLabel;
class QPushButton;
class QLineEdit;
class QVBoxLayout;

class Tunti35ShareDialog : public QDialog
{
    Q_OBJECT
public:
    explicit Tunti35ShareDialog(const QPixmap& screenshot, 
                                const QString& shareUrl,
                                QWidget* parent = nullptr);

private slots:
    void copyLink();
    void openInBrowser();
    void copyImage();

private:
    void setupUI();
    void applyDarkTheme();
    
    QPixmap m_screenshot;
    QString m_shareUrl;
    
    QLabel* m_thumbnailLabel;
    QLineEdit* m_urlLineEdit;
    QPushButton* m_copyLinkButton;
    QPushButton* m_openBrowserButton;
    QPushButton* m_copyImageButton;
    QLabel* m_statusLabel;
};
