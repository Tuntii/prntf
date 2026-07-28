// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2024 Flameshot Contributors

#pragma once

#include <QDialog>

class QLineEdit;
class QPushButton;
class QLabel;
class Tunti35Auth;

class Tunti35LoginDialog : public QDialog
{
    Q_OBJECT

public:
    explicit Tunti35LoginDialog(QWidget* parent = nullptr);

private slots:
    void onLoginClicked();
    void onLoginSuccess(const QString& jwtToken);
    void onLoginFailed(const QString& error);
    void onRegistrationSuccess(const QString& sessionToken);
    void onRegistrationFailed(const QString& error);

private:
    void setupUI();
    void applyDarkTheme();
    void startLogin();

    QLineEdit* m_usernameEdit;
    QLineEdit* m_passwordEdit;
    QPushButton* m_loginButton;
    QPushButton* m_cancelButton;
    QLabel* m_statusLabel;
    Tunti35Auth* m_auth;

    // Pending credentials while device is being registered
    QString m_pendingUsername;
    QString m_pendingPassword;
};
