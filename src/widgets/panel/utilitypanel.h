// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#pragma once

#include "src/tools/capturetool.h"
#include <QPointer>
#include <QWidget>

class QVBoxLayout;
class QPropertyAnimation;
class QScrollArea;
class QPushButton;
class QListWidget;
class QPushButton;
class CaptureWidget;
class QGraphicsOpacityEffect;

class UtilityPanel : public QWidget
{
    Q_OBJECT
public:
    explicit UtilityPanel(CaptureWidget* captureWidget);

    [[nodiscard]] QWidget* toolWidget() const;
    void setToolWidget(QWidget* weight);
    void clearToolWidget();
    void pushWidget(QWidget* widget);
    void fillCaptureTools(
      const QList<QPointer<CaptureTool>>& captureToolObjectsHistory);
    void setActiveLayer(int index);
    int activeLayerIndex();
    bool isVisible() const;
    void setClickedButton(QWidget* button);

signals:
    void layerChanged(int layer);
    void moveUpClicked(int currentRow);
    void moveDownClicked(int currentRow);

public slots:
    void toggle();
    void hide();
    void show();
    void slotButtonDelete(bool clicked);
    void onCurrentRowChanged(int currentRow);
    void updatePosition();

private slots:
    void slotUpClicked(bool clicked);
    void slotDownClicked(bool clicked);

private:
    void initInternalPanel();
    QPoint calculateOptimalPosition();
    QPoint adjustVerticalPosition(const QPoint& position, const QSize& panelSize);
    QRect getToolButtonsArea() const;

    QPointer<QWidget> m_toolWidget;
    QPointer<QWidget> m_clickedButton;
    QScrollArea* m_internalPanel;
    QVBoxLayout* m_upLayout;
    QVBoxLayout* m_bottomLayout;
    QVBoxLayout* m_layout;
    QPropertyAnimation* m_fadeInAnimation;
    QPropertyAnimation* m_fadeOutAnimation;
    QGraphicsOpacityEffect* m_opacityEffect;
    QVBoxLayout* m_layersLayout;
    QListWidget* m_captureTools;
    QPushButton* m_buttonDelete;
    QPushButton* m_buttonMoveUp;
    QPushButton* m_buttonMoveDown;
    CaptureWidget* m_captureWidget;
};
