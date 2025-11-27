// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#include "utilitypanel.h"
#include "capturewidget.h"
#include "src/utils/colorutils.h"
#include "src/utils/pathinfo.h"
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QScrollArea>
#include <QTimer>
#include <QScreen>
#include <QGuiApplication>
#include <QWindow>

UtilityPanel::UtilityPanel(CaptureWidget* captureWidget)
  : QWidget(captureWidget)
  , m_captureWidget(captureWidget)
  , m_clickedButton(nullptr)
  , m_internalPanel(nullptr)
  , m_upLayout(nullptr)
  , m_bottomLayout(nullptr)
  , m_layout(nullptr)
  , m_fadeInAnimation(nullptr)
  , m_fadeOutAnimation(nullptr)
  , m_opacityEffect(nullptr)
  , m_layersLayout(nullptr)
  , m_captureTools(nullptr)
  , m_buttonDelete(nullptr)
  , m_buttonMoveUp(nullptr)
  , m_buttonMoveDown(nullptr)
{
    initInternalPanel();
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setCursor(Qt::ArrowCursor);

    // Create opacity effect for fade animations
    m_opacityEffect = new QGraphicsOpacityEffect(this);
    m_opacityEffect->setOpacity(1.0);
    m_internalPanel->setGraphicsEffect(m_opacityEffect);

    // Create fade in animation
    m_fadeInAnimation = new QPropertyAnimation(m_opacityEffect, "opacity", this);
    m_fadeInAnimation->setEasingCurve(QEasingCurve::InOutQuad);
    m_fadeInAnimation->setDuration(200);
    m_fadeInAnimation->setStartValue(0.0);
    m_fadeInAnimation->setEndValue(1.0);

    // Create fade out animation
    m_fadeOutAnimation = new QPropertyAnimation(m_opacityEffect, "opacity", this);
    m_fadeOutAnimation->setEasingCurve(QEasingCurve::InOutQuad);
    m_fadeOutAnimation->setDuration(200);
    m_fadeOutAnimation->setStartValue(1.0);
    m_fadeOutAnimation->setEndValue(0.0);

    connect(m_fadeOutAnimation,
            &QPropertyAnimation::finished,
            m_internalPanel,
            &QWidget::hide);

    // Connect to screen geometry changes
    QScreen* screen = QGuiApplication::primaryScreen();
    if (screen) {
        connect(screen, &QScreen::geometryChanged, this, &UtilityPanel::updatePosition);
    }

#if (defined(Q_OS_WIN) || defined(Q_OS_MACOS))
    move(0, 0);
#endif
    hide();
}

QWidget* UtilityPanel::toolWidget() const
{
    return m_toolWidget;
}

void UtilityPanel::setToolWidget(QWidget* widget)
{
    if (m_toolWidget != nullptr) {
        m_toolWidget->hide();
        m_toolWidget->setParent(this);
        m_toolWidget->deleteLater();
    }
    if (widget != nullptr) {
        m_toolWidget = widget;
        m_toolWidget->setSizePolicy(QSizePolicy::Ignored,
                                    QSizePolicy::Preferred);
        m_upLayout->addWidget(widget);
    }
}

void UtilityPanel::clearToolWidget()
{
    if (m_toolWidget != nullptr) {
        m_toolWidget->deleteLater();
    }
}

void UtilityPanel::pushWidget(QWidget* widget)
{
    m_layout->insertWidget(m_layout->count() - 1, widget);
}

void UtilityPanel::show()
{
    if (!m_internalPanel->isHidden()) {
        return;
    }
    
    // Calculate optimal position before showing
    QPoint optimalPosition = calculateOptimalPosition();
    move(optimalPosition);
    
    setAttribute(Qt::WA_TransparentForMouseEvents, false);
    
    // Show the panel and start fade in animation
    m_internalPanel->show();
    QWidget::show();
    m_fadeInAnimation->start();
}

void UtilityPanel::setClickedButton(QWidget* button)
{
    m_clickedButton = button;
}

void UtilityPanel::hide()
{
    if (m_internalPanel->isHidden()) {
        return;
    }
    setAttribute(Qt::WA_TransparentForMouseEvents);
    
    // Start fade out animation
    // The panel will be hidden when animation finishes (connected in constructor)
    m_fadeOutAnimation->start();
    QWidget::hide();
}

void UtilityPanel::toggle()
{
    if (m_internalPanel->isHidden()) {
        show();
    } else {
        hide();
    }
}

void UtilityPanel::initInternalPanel()
{
    m_internalPanel = new QScrollArea(this);
    m_internalPanel->setAttribute(Qt::WA_NoMousePropagation);
    auto* widget = new QWidget();
    m_internalPanel->setWidget(widget);
    m_internalPanel->setWidgetResizable(true);

    m_layout = new QVBoxLayout();
    m_upLayout = new QVBoxLayout();
    m_bottomLayout = new QVBoxLayout();
    m_layersLayout = new QVBoxLayout();
    m_layout->addLayout(m_upLayout);
    m_layout->addLayout(m_bottomLayout);
    m_bottomLayout->addLayout(m_layersLayout);
    widget->setLayout(m_layout);

    // Apply dark theme styling
    QString panelStyle = QStringLiteral(
        "QScrollArea {"
        "    background-color: #0d1323;"
        "    border: 1px solid #1f2a44;"
        "    border-radius: 4px;"
        "}"
        "QWidget {"
        "    background-color: #0d1323;"
        "    color: #e4e6eb;"
        "}"
    );
    m_internalPanel->setStyleSheet(panelStyle);
    
    // Set layout margins and spacing
    m_layout->setContentsMargins(16, 16, 16, 16);
    m_layout->setSpacing(16);
    m_upLayout->setContentsMargins(0, 0, 0, 0);
    m_upLayout->setSpacing(12);
    m_bottomLayout->setContentsMargins(0, 0, 0, 0);
    m_bottomLayout->setSpacing(12);
    m_layersLayout->setContentsMargins(0, 0, 0, 0);
    m_layersLayout->setSpacing(8);
    
    m_internalPanel->hide();

    // Add header section with "Layers" title
    auto* headerLabel = new QLabel(tr("Layers"), this);
    headerLabel->setStyleSheet(
        "QLabel {"
        "    color: #e4e6eb;"
        "    font-size: 14px;"
        "    font-weight: bold;"
        "    padding: 0px;"
        "    margin: 0px 0px 8px 0px;"
        "}"
    );
    m_layersLayout->addWidget(headerLabel);

    m_captureTools = new QListWidget(this);
    m_captureTools->setStyleSheet(
        "QListWidget {"
        "    background-color: #0d1323;"
        "    border: none;"
        "    outline: none;"
        "    color: #e4e6eb;"
        "}"
        "QListWidget::item {"
        "    height: 40px;"
        "    padding: 8px 12px;"
        "    border-radius: 4px;"
        "    background-color: transparent;"
        "}"
        "QListWidget::item:hover {"
        "    background-color: rgba(92, 124, 250, 0.18);"
        "}"
        "QListWidget::item:selected {"
        "    background-color: #5c7cfa;"
        "    color: #e4e6eb;"
        "}"
    );
    connect(m_captureTools,
            &QListWidget::currentRowChanged,
            this,
            &UtilityPanel::onCurrentRowChanged);

    m_layersLayout->addWidget(m_captureTools);

    auto* layersButtons = new QHBoxLayout();
    layersButtons->setSpacing(8);
    m_layersLayout->addLayout(layersButtons);

    // Style for control buttons
    QString buttonStyle = 
        "QPushButton {"
        "    background-color: #141c31;"
        "    border: 1px solid #1f2a44;"
        "    border-radius: 4px;"
        "    min-height: 36px;"
        "    max-height: 36px;"
        "    min-width: 36px;"
        "    padding: 6px;"
        "    color: #e4e6eb;"
        "}"
        "QPushButton:hover {"
        "    background-color: rgba(92, 124, 250, 0.18);"
        "    border: 1px solid #5c7cfa;"
        "}"
        "QPushButton:pressed {"
        "    background-color: #5c7cfa;"
        "}"
        "QPushButton:disabled {"
        "    background-color: #0d1323;"
        "    border: 1px solid #1f2a44;"
        "    opacity: 0.5;"
        "}";

    bool isDark = ColorUtils::colorIsDark(QColor("#0d1323"));
    QString coloredIconPath =
      isDark ? PathInfo::whiteIconPath() : PathInfo::blackIconPath();

    m_buttonMoveUp = new QPushButton(this);
    m_buttonMoveUp->setIcon(QIcon(coloredIconPath + "move_up.svg"));
    m_buttonMoveUp->setStyleSheet(buttonStyle);
    m_buttonMoveUp->setDisabled(true);

    m_buttonMoveDown = new QPushButton(this);
    m_buttonMoveDown->setIcon(QIcon(coloredIconPath + "move_down.svg"));
    m_buttonMoveDown->setStyleSheet(buttonStyle);
    m_buttonMoveDown->setDisabled(true);

    m_buttonDelete = new QPushButton(this);
    m_buttonDelete->setIcon(QIcon(coloredIconPath + "delete.svg"));
    m_buttonDelete->setStyleSheet(buttonStyle);
    m_buttonDelete->setDisabled(true);

    layersButtons->addWidget(m_buttonMoveUp);
    layersButtons->addWidget(m_buttonMoveDown);
    layersButtons->addWidget(m_buttonDelete);
    layersButtons->addStretch();

    connect(m_buttonDelete,
            &QPushButton::clicked,
            this,
            &UtilityPanel::slotButtonDelete);

    connect(m_buttonMoveUp,
            &QPushButton::clicked,
            this,
            &UtilityPanel::slotUpClicked);

    connect(m_buttonMoveDown,
            &QPushButton::clicked,
            this,
            &UtilityPanel::slotDownClicked);

    // Bottom
    auto* closeButton = new QPushButton(this);
    closeButton->setText(tr("Close"));
    closeButton->setStyleSheet(
        "QPushButton {"
        "    background-color: #141c31;"
        "    border: 1px solid #1f2a44;"
        "    border-radius: 4px;"
        "    min-height: 36px;"
        "    padding: 8px 16px;"
        "    color: #e4e6eb;"
        "    font-size: 13px;"
        "}"
        "QPushButton:hover {"
        "    background-color: rgba(92, 124, 250, 0.18);"
        "    border: 1px solid #5c7cfa;"
        "}"
        "QPushButton:pressed {"
        "    background-color: #5c7cfa;"
        "}"
    );
    connect(closeButton, &QPushButton::clicked, this, &UtilityPanel::toggle);
    m_bottomLayout->addWidget(closeButton);
}

void UtilityPanel::fillCaptureTools(
  const QList<QPointer<CaptureTool>>& captureToolObjects)
{
    int currentSelection = m_captureTools->currentRow();
    m_captureTools->clear();
    m_captureTools->addItem(tr("<Empty>"));

    for (auto toolItem : captureToolObjects) {
        auto* item = new QListWidgetItem(
          toolItem->icon(QColor(Qt::white), false), toolItem->info());
        m_captureTools->addItem(item);
    }
    if (currentSelection >= 0 && currentSelection < m_captureTools->count()) {
        m_captureTools->setCurrentRow(currentSelection);
    }
}

void UtilityPanel::setActiveLayer(int index)
{
    Q_ASSERT(index >= -1);
    m_captureTools->setCurrentRow(index + 1);
}

int UtilityPanel::activeLayerIndex()
{
    return m_captureTools->currentRow() >= 0 ? m_captureTools->currentRow() - 1
                                             : -1;
}

void UtilityPanel::onCurrentRowChanged(int currentRow)
{
    m_buttonDelete->setDisabled(currentRow <= 0);
    m_buttonMoveDown->setDisabled(currentRow == 0 ||
                                  currentRow + 1 == m_captureTools->count());
    m_buttonMoveUp->setDisabled(currentRow <= 1);

    emit layerChanged(activeLayerIndex());
}

void UtilityPanel::slotUpClicked(bool clicked)
{
    Q_UNUSED(clicked);
    // subtract 1 because there's <empty> in m_captureTools as [0] element
    int toolRow = m_captureTools->currentRow() - 1;
    m_captureTools->setCurrentRow(toolRow);
    emit moveUpClicked(toolRow);
}

void UtilityPanel::slotDownClicked(bool clicked)
{
    Q_UNUSED(clicked);
    // subtract 1 because there's <empty> in m_captureTools as [0] element
    int toolRow = m_captureTools->currentRow() - 1;
    m_captureTools->setCurrentRow(toolRow + 2);
    emit moveDownClicked(toolRow);
}

void UtilityPanel::slotButtonDelete(bool clicked)
{
    Q_UNUSED(clicked)
    int currentRow = m_captureTools->currentRow();
    if (currentRow > 0) {
        m_captureWidget->removeToolObject(currentRow);
        if (currentRow >= m_captureTools->count()) {
            currentRow = m_captureTools->count() - 1;
        }
    } else {
        currentRow = 0;
    }
    m_captureTools->setCurrentRow(currentRow);
}

bool UtilityPanel::isVisible() const
{
    return !m_internalPanel->isHidden();
}

void UtilityPanel::updatePosition()
{
    // Only reposition if panel is currently visible
    if (isVisible()) {
        QPoint optimalPosition = calculateOptimalPosition();
        move(optimalPosition);
    }
}

QRect UtilityPanel::getToolButtonsArea() const
{
    // If we have a clicked button, use its position
    if (m_clickedButton) {
        // Get the button's geometry in the capture widget's coordinate system
        QRect buttonRect = m_clickedButton->geometry();
        QPoint buttonPos = m_clickedButton->pos();
        
        // Return the button's rectangle
        return QRect(buttonPos, buttonRect.size());
    }
    
    // Fallback: Get the capture widget's button handler to find tool buttons area
    // Use a simple heuristic: tool buttons are typically on the left side of the capture screen
    
    // Get the capture widget geometry
    QRect captureRect = m_captureWidget->rect();
    
    // Tool buttons are typically positioned on the left side
    // We'll estimate a reasonable area based on typical button sizes
    const int BUTTON_SIZE = 40;  // Typical button size
    const int BUTTON_MARGIN = 10;
    
    // Create a rectangle representing the tool buttons area on the left
    QRect toolButtonsArea(
        captureRect.left() + BUTTON_MARGIN,
        captureRect.top() + captureRect.height() / 4,
        BUTTON_SIZE,
        captureRect.height() / 2
    );
    
    return toolButtonsArea;
}

QPoint UtilityPanel::calculateOptimalPosition()
{
    const int SCREEN_EDGE_MARGIN = 10;
    const int PANEL_WIDTH = 280;
    
    // Get tool buttons area
    QRect toolButtonsRect = getToolButtonsArea();
    
    // Get screen geometry - use the screen at the button's position
    // This ensures the panel appears on the correct monitor in multi-monitor setups
    QPoint buttonGlobalPos = m_captureWidget->mapToGlobal(toolButtonsRect.center());
    QScreen* screen = QGuiApplication::screenAt(buttonGlobalPos);
    if (!screen) {
        screen = QGuiApplication::primaryScreen();
    }
    QRect screenGeometry = screen->geometry();
    qreal screenDpr = screen->devicePixelRatio();
    
    // Adjust screen geometry for device pixel ratio
    screenGeometry.moveTo(
        int(screenGeometry.x() / screenDpr),
        int(screenGeometry.y() / screenDpr));
    
    // Convert from global coordinates to widget-local coordinates
    screenGeometry = QRect(m_captureWidget->mapFromGlobal(screenGeometry.topLeft()),
                          screenGeometry.size());
    
    // Calculate panel size
    int panelHeight = qMin(height(), screenGeometry.height() - 2 * SCREEN_EDGE_MARGIN);
    QSize panelSize(PANEL_WIDTH, panelHeight);
    
    // Try positioning on the right side of tool buttons first
    QPoint rightPosition(
        toolButtonsRect.right() + SCREEN_EDGE_MARGIN,
        toolButtonsRect.top()
    );
    
    // Convert to global coordinates for screen boundary checking
    QPoint globalRightPos = m_captureWidget->mapToGlobal(rightPosition);
    
    // Check if panel fits on the right side
    if (globalRightPos.x() + panelSize.width() + SCREEN_EDGE_MARGIN <= screenGeometry.right()) {
        // Fits on right, adjust vertical position
        return adjustVerticalPosition(rightPosition, panelSize);
    } else {
        // Position on left side
        QPoint leftPosition(
            toolButtonsRect.left() - panelSize.width() - SCREEN_EDGE_MARGIN,
            toolButtonsRect.top()
        );
        return adjustVerticalPosition(leftPosition, panelSize);
    }
}

QPoint UtilityPanel::adjustVerticalPosition(const QPoint& position, const QSize& panelSize)
{
    const int SCREEN_EDGE_MARGIN = 10;
    
    // Get screen geometry - use the screen at the position
    QPoint globalPos = m_captureWidget->mapToGlobal(position);
    QScreen* screen = QGuiApplication::screenAt(globalPos);
    if (!screen) {
        screen = QGuiApplication::primaryScreen();
    }
    QRect screenGeometry = screen->geometry();
    qreal screenDpr = screen->devicePixelRatio();
    
    // Adjust screen geometry for device pixel ratio
    screenGeometry.moveTo(
        int(screenGeometry.x() / screenDpr),
        int(screenGeometry.y() / screenDpr));
    
    // Convert from global coordinates to widget-local coordinates
    screenGeometry = QRect(m_captureWidget->mapFromGlobal(screenGeometry.topLeft()),
                          screenGeometry.size());
    
    QPoint adjustedPosition = position;
    
    // Ensure panel doesn't go below screen (using local coordinates)
    if (adjustedPosition.y() + panelSize.height() > screenGeometry.bottom() - SCREEN_EDGE_MARGIN) {
        adjustedPosition.setY(screenGeometry.bottom() - panelSize.height() - SCREEN_EDGE_MARGIN);
    }
    
    // Ensure panel doesn't go above screen (using local coordinates)
    if (adjustedPosition.y() < screenGeometry.top() + SCREEN_EDGE_MARGIN) {
        adjustedPosition.setY(screenGeometry.top() + SCREEN_EDGE_MARGIN);
    }
    
    return adjustedPosition;
}
