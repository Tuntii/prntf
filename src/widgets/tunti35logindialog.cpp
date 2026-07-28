// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2024 Flameshot Contributors

#include "tunti35logindialog.h"
#include "src/tools/imgupload/storages/tunti35/tunti35auth.h"
#include "src/tools/imgupload/storages/tunti35/tunti35config.h"
#include "src/utils/globalvalues.h"
#include <QApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScreen>
#include <QTimer>
#include <QVBoxLayout>

Tunti35LoginDialog::Tunti35LoginDialog(QWidget* parent)
  : QDialog(parent)
  , m_auth(new Tunti35Auth(this))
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
    

 // Connect signals
    connect(m_auth, &Tunti35Auth::loginSuccess, this, &Tunti35LoginDialog::onLoginSuccess);
    connect(m_auth, &Tunti35Auth::loginFailed, this, &Tunti35LoginDialog::onLoginFailed);
    connect(m_auth, &Tunti35Auth::registrationSuccess, this, &Tunti35LoginDialog::onRegistrationSuccess);
    connect(m_auth, &Tunti35Auth::registrationFailed, this, &Tunti35LoginDialog::onRegistrationFailed);
}

void Tunti35LoginDialog::setupUI()
{
    setWindowTitle(tr("Login to prn.tf"));
    setWindowIcon(QIcon(GlobalValues::iconPath()));
    setModal(true);
    setMinimumWidth(400);
    
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(16);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    
    // Title
    auto* titleLabel = new QLabel(tr("Login to your prn.tf account"), this);
    titleLabel->setStyleSheet("font-size: 14pt; font-weight: bold;");
    mainLayout->addWidget(titleLabel);
    
    // Username field
    auto* usernameLabel = new QLabel(tr("Username:"), this);
    mainLayout->addWidget(usernameLabel);
    
    m_usernameEdit = new QLineEdit(this);
    m_usernameEdit->setPlaceholderText(tr("Enter your username"));
    m_usernameEdit->setFixedHeight(35);
    mainLayout->addWidget(m_usernameEdit);
    
    // Password field
    auto* passwordLabel = new QLabel(tr("Password:"), this);
    mainLayout->addWidget(passwordLabel);
    
    m_passwordEdit = new QLineEdit(this);
    m_passwordEdit->setPlaceholderText(tr("Enter your password"));
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setFixedHeight(35);
    mainLayout->addWidget(m_passwordEdit);
    
    // Status label
    m_statusLabel = new QLabel(this);
    m_statusLabel->setAlignment(Qt::AlignCenter);
    m_statusLabel->setVisible(false);
    mainLayout->addWidget(m_statusLabel);
    
    // Buttons
    auto* buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(12);
    
    m_cancelButton = new QPushButton(tr("Cancel"), this);
    m_cancelButton->setFixedHeight(35);
    connect(m_cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    buttonLayout->addWidget(m_cancelButton);
    
    m_loginButton = new QPushButton(tr("Login"), this);
    m_loginButton->setFixedHeight(35);
    m_loginButton->setDefault(true);
    connect(m_loginButton, &QPushButton::clicked, this, &Tunti35LoginDialog::onLoginClicked);
    buttonLayout->addWidget(m_loginButton);
    
    mainLayout->addLayout(buttonLayout);
    
    // Connect Enter key to login
    connect(m_passwordEdit, &QLineEdit::returnPressed, this, &Tunti35LoginDialog::onLoginClicked);
}

void Tunti35LoginDialog::applyDarkTheme()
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
        "} "
        "QPushButton:default { "
        "  background-color: #5c7cfa; "
        "  border-color: #5c7cfa; "
        "} "
        "QPushButton:default:hover { "
        "  background-color: #748ffc; "
        "}";
    
    setStyleSheet(styleSheet);
}

void Tunti35LoginDialog::onLoginClicked()
{
    QString username = m_usernameEdit->text().trimmed();
    QString password = m_passwordEdit->text();

    if (username.isEmpty() || password.isEmpty()) {
        m_statusLabel->setText(tr("Please enter both username and password"));
        m_statusLabel->setStyleSheet("QLabel { color: #fa5c7c; }");
        m_statusLabel->setVisible(true);
        return;
    }

    // Store credentials in case we need to register first
    m_pendingUsername = username;
    m_pendingPassword = password;

    // Disable inputs
    m_usernameEdit->setEnabled(false);
    m_passwordEdit->setEnabled(false);
    m_loginButton->setEnabled(false);

    // Check if device is registered first - login requires a session token
    // which is only obtained through device registration
    if (!Tunti35Config::isDeviceRegistered()) {
        m_loginButton->setText(tr("Registering..."));
        m_statusLabel->setText(tr("Registering device..."));
        m_statusLabel->setStyleSheet("QLabel { color: #5c7cfa; }");
        m_statusLabel->setVisible(true);

        // Register device first - login will proceed after registration succeeds
        QString deviceId = Tunti35Config::deviceId();
        m_auth->registerDevice(deviceId);
    } else {
        // Device already registered, proceed directly to login
        startLogin();
    }
}

void Tunti35LoginDialog::startLogin()
{
    m_loginButton->setText(tr("Logging in..."));
    m_statusLabel->setText(tr("Authenticating..."));
    m_statusLabel->setStyleSheet("QLabel { color: #5c7cfa; }");
    m_statusLabel->setVisible(true);

    // Trigger login
    m_auth->login(m_pendingUsername, m_pendingPassword);
}

void Tunti35LoginDialog::onRegistrationSuccess(const QString& sessionToken)
{
    // Store the session token from device registration
    Tunti35Config::setSessionToken(sessionToken);

    m_statusLabel->setText(tr("Device registered. Logging in..."));

    // Now proceed with login using stored credentials
    startLogin();
}

void Tunti35LoginDialog::onRegistrationFailed(const QString& error)
{
    // Re-enable inputs
    m_usernameEdit->setEnabled(true);
    m_passwordEdit->setEnabled(true);
    m_loginButton->setEnabled(true);
    m_loginButton->setText(tr("Login"));

    m_statusLabel->setText(tr("✗ Device registration failed: ") + error);
    m_statusLabel->setStyleSheet("QLabel { color: #fa5c7c; }");
    m_statusLabel->setVisible(true);
}

void Tunti35LoginDialog::onLoginSuccess(const QString& jwtToken)
{
    // Store JWT token
    Tunti35Config::setJwtToken(jwtToken);
    
    m_statusLabel->setText(tr("✓ Login successful!"));
    m_statusLabel->setStyleSheet("QLabel { color: #51cf66; }");
    
    // Close dialog after short delay
    QTimer::singleShot(1000, this, &QDialog::accept);
}

void Tunti35LoginDialog::onLoginFailed(const QString& error)
{
    // Re-enable inputs
    m_usernameEdit->setEnabled(true);
    m_passwordEdit->setEnabled(true);
    m_loginButton->setEnabled(true);
    m_loginButton->setText(tr("Login"));
    
    m_statusLabel->setText(tr("✗ Login failed: ") + error);
    m_statusLabel->setStyleSheet("QLabel { color: #fa5c7c; }");
    m_statusLabel->setVisible(true);
}
