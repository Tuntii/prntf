// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2024 Flameshot Contributors

#include "minimalshortcuts.h"
#include "src/utils/confighandler.h"
#include <QHeaderView>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>

MinimalShortcuts::MinimalShortcuts(QWidget* parent)
  : QWidget(parent)
{
    // Define essential shortcuts only
    m_shortcuts = {
        {"TAKE_SCREENSHOT", tr("Take Screenshot (Global)"), "Print"},
        {"TYPE_PENCIL", tr("Pencil"), "P"},
        {"TYPE_ARROW", tr("Arrow"), "A"},
        {"TYPE_RECTANGLE", tr("Rectangle"), "R"},
        {"TYPE_CIRCLE", tr("Circle"), "C"},
        {"TYPE_MARKER", tr("Marker"), "M"},
        {"TYPE_TEXT", tr("Text"), "T"},
        {"TYPE_SELECTION", tr("Selection"), "S"},
        {"TYPE_UNDO", tr("Undo"), "Ctrl+Z"},
        {"TYPE_REDO", tr("Redo"), "Ctrl+Shift+Z"},
        {"TYPE_SAVE", tr("Save"), "Ctrl+S"},
        {"TYPE_COPY", tr("Copy"), "Ctrl+C"},
        {"TYPE_CLOUDUPLOAD", tr("Cloud Upload"), "Ctrl+U"},
        {"TYPE_EXIT", tr("Exit"), "Ctrl+Q"},
    };
    
    setupUI();
    loadShortcuts();
}

void MinimalShortcuts::setupUI()
{
    auto* layout = new QVBoxLayout(this);
    layout->setSpacing(16);
    
    // Info label
    auto* infoLabel = new QLabel(tr("Click on a shortcut to change it"), this);
    infoLabel->setStyleSheet("color: #8b92a8; font-size: 9pt;");
    layout->addWidget(infoLabel);
    
    // Table
    m_table = new QTableWidget(this);
    m_table->setColumnCount(2);
    m_table->setHorizontalHeaderLabels({tr("Action"), tr("Shortcut")});
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->verticalHeader()->setVisible(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::DoubleClicked);
    
    connect(m_table, &QTableWidget::cellDoubleClicked, this, &MinimalShortcuts::editShortcut);
    
    layout->addWidget(m_table);
    
    // Reset button
    auto* buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    
    m_resetButton = new QPushButton(tr("Reset to Defaults"), this);
    connect(m_resetButton, &QPushButton::clicked, this, &MinimalShortcuts::resetToDefaults);
    buttonLayout->addWidget(m_resetButton);
    
    layout->addLayout(buttonLayout);
}

void MinimalShortcuts::loadShortcuts()
{
    ConfigHandler config;
    m_table->setRowCount(m_shortcuts.size());
    
    for (int i = 0; i < m_shortcuts.size(); ++i) {
        const auto& shortcut = m_shortcuts[i];
        
        // Action name
        auto* nameItem = new QTableWidgetItem(shortcut.name);
        nameItem->setFlags(nameItem->flags() & ~Qt::ItemIsEditable);
        m_table->setItem(i, 0, nameItem);
        
        // Shortcut value
        QString value = config.shortcut(shortcut.key);
        if (value.isEmpty()) {
            value = shortcut.defaultValue;
        }
        auto* valueItem = new QTableWidgetItem(value);
        valueItem->setFlags(valueItem->flags() & ~Qt::ItemIsEditable);
        valueItem->setData(Qt::UserRole, shortcut.key);
        m_table->setItem(i, 1, valueItem);
    }
}

void MinimalShortcuts::editShortcut(int row, int column)
{
    if (column != 1) return;
    
    auto* item = m_table->item(row, 1);
    if (!item) return;
    
    QString key = item->data(Qt::UserRole).toString();
    QString currentValue = item->text();
    
    // Create a dialog for editing shortcuts (supports multiple)
    QDialog dialog(this);
    dialog.setWindowTitle(tr("Edit Shortcut"));
    dialog.setMinimumWidth(400);
    
    auto* layout = new QVBoxLayout(&dialog);
    
    auto* infoLabel = new QLabel(tr("Set up to 3 shortcuts for this action.\nAll shortcuts will trigger the same action."), &dialog);
    infoLabel->setStyleSheet("color: #8b92a8; font-size: 9pt;");
    layout->addWidget(infoLabel);
    
    // Special note for screenshot shortcut
    if (key == "TAKE_SCREENSHOT") {
        auto* noteLabel = new QLabel(
            tr("Note: To use Win+Shift+S, you must disable Windows Snipping Tool:\n"
               "Settings → Accessibility → Keyboard → Print Screen shortcut → Off"), 
            &dialog);
        noteLabel->setStyleSheet(
            "color: #fa5c7c; "
            "background-color: rgba(250, 92, 124, 0.15); "
            "padding: 8px; "
            "border-radius: 4px; "
            "border: 1px solid rgba(250, 92, 124, 0.3); "
            "font-size: 9pt;");
        noteLabel->setWordWrap(true);
        layout->addWidget(noteLabel);
    }
    
    // Parse existing shortcuts (comma-separated in storage)
    QStringList shortcuts = currentValue.split(",", Qt::SkipEmptyParts);
    for (QString& s : shortcuts) {
        s = s.trimmed();
    }
    
    // Create key editors for up to 3 shortcuts
    QList<QKeySequenceEdit*> keyEdits;
    for (int i = 0; i < 3; ++i) {
        auto* keyLabel = new QLabel(tr("Shortcut %1:").arg(i + 1), &dialog);
        layout->addWidget(keyLabel);
        
        auto* keyEdit = new QKeySequenceEdit(&dialog);
        if (i < shortcuts.size()) {
            keyEdit->setKeySequence(QKeySequence(shortcuts[i]));
        }
        keyEdits.append(keyEdit);
        layout->addWidget(keyEdit);
    }
    
    auto* buttonBox = new QHBoxLayout();
    auto* okButton = new QPushButton(tr("OK"), &dialog);
    auto* cancelButton = new QPushButton(tr("Cancel"), &dialog);
    
    connect(okButton, &QPushButton::clicked, &dialog, &QDialog::accept);
    connect(cancelButton, &QPushButton::clicked, &dialog, &QDialog::reject);
    
    buttonBox->addStretch();
    buttonBox->addWidget(okButton);
    buttonBox->addWidget(cancelButton);
    layout->addLayout(buttonBox);
    
    if (dialog.exec() == QDialog::Accepted) {
        // Collect all non-empty shortcuts
        QStringList newShortcuts;
        for (auto* keyEdit : keyEdits) {
            QString shortcut = keyEdit->keySequence().toString();
            if (!shortcut.isEmpty()) {
                newShortcuts.append(shortcut);
            }
        }
        
        // Join with comma and save
        QString combinedShortcuts = newShortcuts.join(", ");
        if (combinedShortcuts.isEmpty()) {
            combinedShortcuts = m_shortcuts[row].defaultValue;
        }
        
        item->setText(combinedShortcuts);
        ConfigHandler().setShortcut(key, combinedShortcuts);
    }
}

void MinimalShortcuts::resetToDefaults()
{
    auto reply = QMessageBox::question(
        this,
        tr("Reset Shortcuts"),
        tr("Are you sure you want to reset all shortcuts to their defaults?"),
        QMessageBox::Yes | QMessageBox::No);
    
    if (reply == QMessageBox::Yes) {
        ConfigHandler config;
        for (int i = 0; i < m_shortcuts.size(); ++i) {
            const auto& shortcut = m_shortcuts[i];
            config.setShortcut(shortcut.key, shortcut.defaultValue);
            m_table->item(i, 1)->setText(shortcut.defaultValue);
        }
    }
}
