// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2024 Flameshot Contributors

#include "minimalgeneralconf.h"
#include "src/core/flameshotdaemon.h"
#include "src/utils/confighandler.h"
#include <QCheckBox>
#include <QComboBox>
#include <QFileDialog>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>

MinimalGeneralConf::MinimalGeneralConf(QWidget* parent)
  : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->setSpacing(20);
    layout->setAlignment(Qt::AlignTop);
    
    // Save Path Section
    auto* saveGroup = new QGroupBox(tr("Save Path"), this);
    auto* saveLayout = new QVBoxLayout(saveGroup);
    saveLayout->setSpacing(12);
    
    auto* pathLayout = new QHBoxLayout();
    m_savePath = new QLineEdit(this);
    m_savePath->setText(ConfigHandler().savePath());
    m_savePath->setReadOnly(true);
    pathLayout->addWidget(m_savePath);
    
    auto* changeButton = new QPushButton(tr("Change..."), this);
    connect(changeButton, &QPushButton::clicked, this, &MinimalGeneralConf::changeSavePath);
    pathLayout->addWidget(changeButton);
    
    saveLayout->addLayout(pathLayout);
    
    m_savePathFixed = new QCheckBox(tr("Use fixed path for screenshots"), this);
    m_savePathFixed->setChecked(ConfigHandler().savePathFixed());
    connect(m_savePathFixed, &QCheckBox::toggled, this, [](bool checked) {
        ConfigHandler().setSavePathFixed(checked);
    });
    saveLayout->addWidget(m_savePathFixed);
    
    layout->addWidget(saveGroup);
    
    // Notifications Section
    auto* notifGroup = new QGroupBox(tr("Notifications"), this);
    auto* notifLayout = new QVBoxLayout(notifGroup);
    notifLayout->setSpacing(8);
    
    m_showDesktopNotification = new QCheckBox(tr("Show desktop notifications"), this);
    m_showDesktopNotification->setChecked(ConfigHandler().showDesktopNotification());
    connect(m_showDesktopNotification, &QCheckBox::toggled, this, [](bool checked) {
        ConfigHandler().setShowDesktopNotification(checked);
    });
    notifLayout->addWidget(m_showDesktopNotification);
    
    layout->addWidget(notifGroup);
    
    // Startup Section
    auto* startupGroup = new QGroupBox(tr("Startup"), this);
    auto* startupLayout = new QVBoxLayout(startupGroup);
    startupLayout->setSpacing(8);
    
    m_autostart = new QCheckBox(tr("Launch at startup"), this);
    m_autostart->setChecked(ConfigHandler().startupLaunch());
    connect(m_autostart, &QCheckBox::toggled, this, [](bool checked) {
        ConfigHandler().setStartupLaunch(checked);
    });
    startupLayout->addWidget(m_autostart);
    
    layout->addWidget(startupGroup);
    
    // Advanced Section
    auto* advancedGroup = new QGroupBox(tr("Advanced"), this);
    auto* advancedLayout = new QVBoxLayout(advancedGroup);
    advancedLayout->setSpacing(12);
    
    auto* undoLayout = new QHBoxLayout();
    undoLayout->addWidget(new QLabel(tr("Undo limit:"), this));
    m_undoLimit = new QSpinBox(this);
    m_undoLimit->setMinimum(1);
    m_undoLimit->setMaximum(999);
    m_undoLimit->setValue(ConfigHandler().undoLimit());
    connect(m_undoLimit, QOverload<int>::of(&QSpinBox::valueChanged), this, [](int value) {
        ConfigHandler().setUndoLimit(value);
    });
    undoLayout->addWidget(m_undoLimit);
    undoLayout->addStretch();
    
    advancedLayout->addLayout(undoLayout);
    
    layout->addWidget(advancedGroup);
    
    // Updates Section
    auto* updatesGroup = new QGroupBox(tr("Updates"), this);
    auto* updatesLayout = new QVBoxLayout(updatesGroup);
    updatesLayout->setSpacing(12);
    
    auto* checkButton = new QPushButton(tr("Check for Updates"), this);
    connect(checkButton, &QPushButton::clicked, this, &MinimalGeneralConf::checkForUpdates);
    updatesLayout->addWidget(checkButton);
    
    layout->addWidget(updatesGroup);
    
    layout->addStretch();
}

void MinimalGeneralConf::checkForUpdates()
{
#if !defined(DISABLE_UPDATE_CHECKER)
    // Trigger update check
    if (FlameshotDaemon::instance()) {
        FlameshotDaemon::instance()->getLatestAvailableVersion();
    }
#endif
}

void MinimalGeneralConf::changeSavePath()
{
    QString path = QFileDialog::getExistingDirectory(
        this,
        tr("Choose Save Path"),
        ConfigHandler().savePath());
    
    if (!path.isEmpty()) {
        m_savePath->setText(path);
        ConfigHandler().setSavePath(path);
    }
}
