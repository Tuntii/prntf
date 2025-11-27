// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2024 Flameshot Contributors

#pragma once

#include "src/tools/imgupload/storages/imguploaderbase.h"
#include <QUrl>
#include <QWidget>

class QNetworkReply;
class QNetworkAccessManager;
class QUrl;
class Tunti35Auth;

class Tunti35Uploader : public ImgUploaderBase
{
    Q_OBJECT
public:
    explicit Tunti35Uploader(const QPixmap& capture, QWidget* parent = nullptr);
    void deleteImage(const QString& fileName, const QString& deleteToken) override;

private slots:
    void handleReply(QNetworkReply* reply);
    void handleRegistrationSuccess(const QString& sessionToken);
    void handleRegistrationFailed(const QString& error);

private:
    void upload() override;

private:
    QNetworkAccessManager* m_NetworkAM;
    Tunti35Auth* m_auth;
    QString m_shareUrl;
    QString m_requestInfo;
    bool m_isRetrying;
};
