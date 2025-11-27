// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#include "configwindow.h"
#include "abstractlogger.h"
#include "src/config/minimalgeneralconf.h"
#include "src/config/minimalshortcuts.h"
#include "src/config/visualseditor.h"
#include "src/utils/colorutils.h"
#include "src/utils/confighandler.h"
#include "src/utils/globalvalues.h"
#include "src/utils/pathinfo.h"
#include <QApplication>
#include <QDialogButtonBox>
#include <QFileSystemWatcher>
#include <QIcon>
#include <QKeyEvent>
#include <QLabel>
#include <QSizePolicy>
#include <QTabBar>
#include <QTextStream>
#include <QVBoxLayout>

// ConfigWindow contains the menus where you can configure the application

ConfigWindow::ConfigWindow(QWidget* parent)
  : QWidget(parent)
{
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowIcon(QIcon(GlobalValues::iconPath()));
    setWindowTitle(tr("Settings"));
    setMinimumSize(900, 650);
    
    // Apply dark theme
    setStyleSheet(
        "QWidget { "
        "  background-color: #0d1323; "
        "  color: #e4e6eb; "
        "}"
    );
    
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    
    // Simplified tabs with minimal design
    m_tabWidget = new QTabWidget(this);
    m_tabWidget->tabBar()->setUsesScrollButtons(false);
    layout->addWidget(m_tabWidget);

    connect(ConfigHandler::getInstance(),
            &ConfigHandler::fileChanged,
            this,
            &ConfigWindow::updateChildren);

    // Only keep General and Interface tabs - minimal settings
    // general
    m_generalConfig = new MinimalGeneralConf();
    m_generalConfigTab = new QWidget();
    auto* generalConfigLayout = new QVBoxLayout(m_generalConfigTab);
    generalConfigLayout->setContentsMargins(20, 20, 20, 20);
    generalConfigLayout->setSpacing(16);
    m_generalConfigTab->setLayout(generalConfigLayout);
    generalConfigLayout->addWidget(m_generalConfig);
    generalConfigLayout->addStretch();
    m_tabWidget->addTab(m_generalConfigTab, tr("General"));

    // visuals/interface
    m_visuals = new VisualsEditor();
    m_visualsTab = new QWidget();
    auto* visualsLayout = new QVBoxLayout(m_visualsTab);
    visualsLayout->setContentsMargins(20, 20, 20, 20);
    visualsLayout->setSpacing(16);
    m_visualsTab->setLayout(visualsLayout);
    visualsLayout->addWidget(m_visuals);
    visualsLayout->addStretch();
    m_tabWidget->addTab(m_visualsTab, tr("Interface"));
    
    // shortcuts
    m_shortcuts = new MinimalShortcuts();
    m_shortcutsTab = new QWidget();
    auto* shortcutsLayout = new QVBoxLayout(m_shortcutsTab);
    shortcutsLayout->setContentsMargins(20, 20, 20, 20);
    shortcutsLayout->setSpacing(16);
    m_shortcutsTab->setLayout(shortcutsLayout);
    shortcutsLayout->addWidget(m_shortcuts);
    m_tabWidget->addTab(m_shortcutsTab, tr("Shortcuts"));

    // connect update sigslots
    connect(this,
            &ConfigWindow::updateChildren,
            m_visuals,
            &VisualsEditor::updateComponents);

    // No error indicators - auto-fix handles everything
}

void ConfigWindow::keyPressEvent(QKeyEvent* e)
{
    if (e->key() == Qt::Key_Escape) {
        close();
    }
}

// Error indicator removed - configuration auto-fixes issues now
