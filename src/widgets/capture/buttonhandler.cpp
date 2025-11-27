// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2017-2019 Alejandro Sirgo Rica & Contributors

#include "buttonhandler.h"
#include "src/tools/capturetool.h"
#include "src/utils/globalvalues.h"
#include <QPoint>
#include <QScreen>

// ButtonHandler is a handler for every active button. It makes easier to
// manipulate the buttons as a unit.

ButtonHandler::ButtonHandler(const QVector<CaptureToolButton*>& v,
                             QObject* parent)
  : QObject(parent)
{
    setButtons(v);
    init();
}

ButtonHandler::ButtonHandler(QObject* parent)
  : QObject(parent)
{
    init();
}

void ButtonHandler::hide()
{
    for (CaptureToolButton* b : m_vectorButtons) {
        b->hide();
    }
}

void ButtonHandler::show()
{
    if (m_vectorButtons.isEmpty() || m_vectorButtons.first()->isVisible()) {
        return;
    }
    for (CaptureToolButton* b : m_vectorButtons) {
        b->animatedShow();
    }
}

bool ButtonHandler::isVisible() const
{
    bool ret = true;
    for (const CaptureToolButton* b : m_vectorButtons) {
        if (!b->isVisible()) {
            ret = false;
            break;
        }
    }
    return ret;
}

bool ButtonHandler::buttonsAreInside() const
{
    return m_buttonsAreInside;
}

size_t ButtonHandler::size() const
{
    return m_vectorButtons.size();
}

// updatePosition updates the position of the buttons around the
// selection area. Action buttons (undo, redo, exit, pin, save) go on the right,
// tool buttons go on the bottom.
void ButtonHandler::updatePosition(const QRect& selection)
{
    resetRegionTrack();
    if (m_vectorButtons.isEmpty()) {
        return;
    }
    
    // Copy of the selection area for internal modifications
    m_selection = intersectWithAreas(selection);
    updateBlockedSides();
    ensureSelectionMinimumSize();
    
    // Position action buttons on the right side
    if (!m_actionButtons.isEmpty() && !m_blockedRight) {
        int actionCount = m_actionButtons.size();
        QPoint center = QPoint(m_selection.right() + m_separator,
                              m_selection.center().y());
        QVector<QPoint> positions = verticalPoints(center, actionCount, false);
        
        for (int i = 0; i < actionCount && i < positions.size(); ++i) {
            m_actionButtons[i]->move(positions[i]);
        }
    } else if (!m_actionButtons.isEmpty() && m_blockedRight) {
        // If right side is blocked, place action buttons inside on the right
        int actionCount = m_actionButtons.size();
        QPoint center = QPoint(m_selection.right() - m_buttonExtendedSize,
                              m_selection.center().y());
        QVector<QPoint> positions = verticalPoints(center, actionCount, false);
        
        for (int i = 0; i < actionCount && i < positions.size(); ++i) {
            m_actionButtons[i]->move(positions[i]);
        }
        m_buttonsAreInside = true;
    }
    
    // Position tool buttons on the bottom
    if (!m_toolButtons.isEmpty() && !m_blockedBotton) {
        int toolCount = m_toolButtons.size();
        int buttonsPerRow = (m_selection.width() + m_separator) / m_buttonExtendedSize;
        
        if (toolCount <= buttonsPerRow) {
            // Single row at the bottom
            QPoint center = QPoint(m_selection.center().x(),
                                  m_selection.bottom() + m_separator);
            QVector<QPoint> positions = horizontalPoints(center, toolCount, true);
            
            for (int i = 0; i < toolCount && i < positions.size(); ++i) {
                m_toolButtons[i]->move(positions[i]);
            }
        } else {
            // Multiple rows at the bottom
            int currentIndex = 0;
            int row = 0;
            while (currentIndex < toolCount) {
                int buttonsInThisRow = qMin(buttonsPerRow, toolCount - currentIndex);
                QPoint center = QPoint(m_selection.center().x(),
                                      m_selection.bottom() + m_separator + (row * m_buttonExtendedSize));
                QVector<QPoint> positions = horizontalPoints(center, buttonsInThisRow, true);
                
                for (int i = 0; i < buttonsInThisRow && i < positions.size(); ++i) {
                    m_toolButtons[currentIndex]->move(positions[i]);
                    currentIndex++;
                }
                row++;
            }
        }
    } else if (!m_toolButtons.isEmpty() && m_blockedBotton) {
        // If bottom is blocked, place tool buttons inside at the bottom
        int toolCount = m_toolButtons.size();
        int buttonsPerRow = m_selection.width() / m_buttonExtendedSize;
        
        if (buttonsPerRow > 0) {
            int currentIndex = 0;
            int row = 0;
            while (currentIndex < toolCount) {
                int buttonsInThisRow = qMin(buttonsPerRow, toolCount - currentIndex);
                QPoint center = QPoint(m_selection.center().x(),
                                      m_selection.bottom() - m_buttonExtendedSize - (row * m_buttonExtendedSize));
                QVector<QPoint> positions = horizontalPoints(center, buttonsInThisRow, true);
                
                for (int i = 0; i < buttonsInThisRow && i < positions.size(); ++i) {
                    m_toolButtons[currentIndex]->move(positions[i]);
                    currentIndex++;
                }
                row++;
            }
            m_buttonsAreInside = true;
        }
    }
}

int ButtonHandler::calculateShift(int elements, bool reverse) const
{
    int shift = 0;
    if (elements % 2 == 0) {
        shift = m_buttonExtendedSize * (elements / 2) - (m_separator / 2);
    } else {
        shift =
          m_buttonExtendedSize * ((elements - 1) / 2) + m_buttonBaseSize / 2;
    }
    if (!reverse) {
        shift -= m_buttonBaseSize;
    }

    return shift;
}
// horizontalPoints is an auxiliary method for the button position computation.
// starts from a known center and keeps adding elements horizontally
// and returns the computed positions.
QVector<QPoint> ButtonHandler::horizontalPoints(const QPoint& center,
                                                const int elements,
                                                const bool leftToRight) const
{
    QVector<QPoint> res;
    // Distance from the center to start adding buttons
    int shift = calculateShift(elements, leftToRight);

    int x = leftToRight ? center.x() - shift : center.x() + shift;
    QPoint i(x, center.y());
    while (elements > res.length()) {
        res.append(i);
        leftToRight ? i.setX(i.x() + m_buttonExtendedSize)
                    : i.setX(i.x() - m_buttonExtendedSize);
    }
    return res;
}

// verticalPoints is an auxiliary method for the button position computation.
// starts from a known center and keeps adding elements vertically
// and returns the computed positions.
QVector<QPoint> ButtonHandler::verticalPoints(const QPoint& center,
                                              const int elements,
                                              const bool upToDown) const
{
    QVector<QPoint> res;
    // Distance from the center to start adding buttons
    int shift = calculateShift(elements, upToDown);

    int y = upToDown ? center.y() - shift : center.y() + shift;
    QPoint i(center.x(), y);
    while (elements > res.length()) {
        res.append(i);
        upToDown ? i.setY(i.y() + m_buttonExtendedSize)
                 : i.setY(i.y() - m_buttonExtendedSize);
    }
    return res;
}

QRect ButtonHandler::intersectWithAreas(const QRect& rect)
{
    QRect res;
    for (const QRect& r : m_screenRegions) {
        QRect temp = rect.intersected(r);
        if (temp.height() * temp.width() > res.height() * res.width()) {
            res = temp;
        }
    }
    return res;
}

void ButtonHandler::init()
{
    // Reduced separator for compact minimal layout
    m_separator = GlobalValues::buttonBaseSize() / 6;
}

void ButtonHandler::resetRegionTrack()
{
    m_buttonsAreInside = false;
}

void ButtonHandler::updateBlockedSides()
{
    QRegion screenRegion{};
    for (const QRect& rect : m_screenRegions) {
        screenRegion += rect;
    }

    const int EXTENSION = m_separator * 2 + m_buttonBaseSize;
    // Right
    QPoint pointA(m_selection.right() + EXTENSION, m_selection.bottom());
    QPoint pointB(pointA.x(), m_selection.top());
    m_blockedRight =
      !(screenRegion.contains(pointA) && screenRegion.contains(pointB));
    // Left
    pointA.setX(m_selection.left() - EXTENSION);
    pointB.setX(pointA.x());
    m_blockedLeft =
      !(screenRegion.contains(pointA) && screenRegion.contains(pointB));
    // Bottom
    pointA = QPoint(m_selection.left(), m_selection.bottom() + EXTENSION);
    pointB = QPoint(m_selection.right(), pointA.y());
    m_blockedBotton =
      !(screenRegion.contains(pointA) && screenRegion.contains(pointB));
    // Top
    pointA.setY(m_selection.top() - EXTENSION);
    pointB.setY(pointA.y());
    m_blockedTop =
      !(screenRegion.contains(pointA) && screenRegion.contains(pointB));
    // Auxiliary
    m_oneHorizontalBlocked =
      (!m_blockedRight && m_blockedLeft) || (m_blockedRight && !m_blockedLeft);
    m_horizontalyBlocked = (m_blockedRight && m_blockedLeft);
    m_allSidesBlocked =
      (m_blockedBotton && m_horizontalyBlocked && m_blockedTop);
}

void ButtonHandler::expandSelection()
{
    int& s = m_buttonExtendedSize;
    m_selection = m_selection + QMargins(s, s, s, s);
    m_selection = intersectWithAreas(m_selection);
}

void ButtonHandler::positionButtonsInside(int index)
{
    // Position the buttons in the botton-center of the main but inside of the
    // selection.
    QRect mainArea = m_selection;
    mainArea = intersectWithAreas(mainArea);
    const int buttonsPerRow = (mainArea.width()) / (m_buttonExtendedSize);
    if (buttonsPerRow == 0) {
        return;
    }
    QPoint center =
      QPoint(mainArea.center().x(), mainArea.bottom() - m_buttonExtendedSize);

    while (m_vectorButtons.size() > index) {
        int addCounter = buttonsPerRow;
        addCounter = qBound(0, addCounter, m_vectorButtons.size() - index);
        QVector<QPoint> positions = horizontalPoints(center, addCounter, true);
        moveButtonsToPoints(positions, index);
        center.setY(center.y() - m_buttonExtendedSize);
    }

    m_buttonsAreInside = true;
}

void ButtonHandler::ensureSelectionMinimumSize()
{
    // Detect if a side is smaller than a button in order to prevent collision
    // and redimension the base area to the base size of a single button per
    // side
    if (m_selection.width() < m_buttonBaseSize) {
        if (!m_blockedLeft) {
            m_selection.setX(m_selection.x() -
                             (m_buttonBaseSize - m_selection.width()) / 2);
        }
        m_selection.setWidth(m_buttonBaseSize);
    }
    if (m_selection.height() < m_buttonBaseSize) {
        if (!m_blockedTop) {
            m_selection.setY(m_selection.y() -
                             (m_buttonBaseSize - m_selection.height()) / 2);
        }
        m_selection.setHeight(m_buttonBaseSize);
    }
}

void ButtonHandler::moveButtonsToPoints(const QVector<QPoint>& points,
                                        int& index)
{
    for (const QPoint& p : points) {
        auto* button = m_vectorButtons[index];
        button->move(p);
        ++index;
    }
}

void ButtonHandler::adjustHorizontalCenter(QPoint& center)
{
    if (m_blockedLeft) {
        center.setX(center.x() + m_buttonExtendedSize / 2);
    } else if (m_blockedRight) {
        center.setX(center.x() - m_buttonExtendedSize / 2);
    }
}

// setButtons redefines the buttons of the button handler
void ButtonHandler::setButtons(const QVector<CaptureToolButton*>& v)
{
    if (v.isEmpty()) {
        return;
    }

    for (CaptureToolButton* b : m_vectorButtons) {
        delete (b);
    }
    m_vectorButtons = v;
    
    // Separate buttons into action buttons (right side) and tool buttons (bottom)
    m_actionButtons.clear();
    m_toolButtons.clear();
    
    for (CaptureToolButton* button : m_vectorButtons) {
        CaptureTool::Type type = button->tool()->type();
        // Action buttons: Undo, Redo, Exit, Pin, Save, Copy, Cloud Upload
        if (type == CaptureTool::TYPE_UNDO ||
            type == CaptureTool::TYPE_REDO ||
            type == CaptureTool::TYPE_EXIT ||
            type == CaptureTool::TYPE_PIN ||
            type == CaptureTool::TYPE_SAVE ||
            type == CaptureTool::TYPE_COPY ||
            type == CaptureTool::TYPE_CLOUDUPLOAD ||
            type == CaptureTool::TYPE_ACCEPT) {
            m_actionButtons.append(button);
        } else {
            // All other buttons are tool buttons
            m_toolButtons.append(button);
        }
    }
    
    m_buttonBaseSize = GlobalValues::buttonBaseSize();
    m_buttonExtendedSize = m_buttonBaseSize + m_separator;
}

bool ButtonHandler::contains(const QPoint& p) const
{
    if (m_vectorButtons.isEmpty()) {
        return false;
    }
    QPoint first(m_vectorButtons.first()->pos());
    QPoint last(m_vectorButtons.last()->pos());
    bool firstIsTopLeft = (first.x() <= last.x() && first.y() <= last.y());
    QPoint topLeft = firstIsTopLeft ? first : last;
    QPoint bottonRight = firstIsTopLeft ? last : first;
    topLeft += QPoint(-m_separator, -m_separator);
    bottonRight += QPoint(m_buttonExtendedSize, m_buttonExtendedSize);
    QRegion r(QRect(topLeft, bottonRight).normalized());
    return r.contains(p);
}

void ButtonHandler::updateScreenRegions(const QVector<QRect>& rects)
{
    m_screenRegions = rects;
}

void ButtonHandler::updateScreenRegions(const QRect& rect)
{
    m_screenRegions = { rect };
}
