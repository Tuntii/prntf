#include "overlaymessage.h"
#include "colorutils.h"
#include "confighandler.h"

#include <QApplication>
#include <QDebug>
#include <QLabel>
#include <QPainter>
#include <QPen>
#include <QScreen>

OverlayMessage::OverlayMessage(QWidget* parent, const QRect& targetArea)
  : QLabel(parent)
  , m_targetArea(targetArea)
{
    // NOTE: do not call the static functions from the constructor
    m_instance = this;
    m_messageStack.push(QString()); // Default message is empty
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAttribute(Qt::WA_AlwaysStackOnTop);
    setAlignment(Qt::AlignCenter);
    setTextFormat(Qt::RichText);

    // Dark theme colors for minimal UI redesign
    m_fillColor = QColor("#0d1323"); // Surface color
    m_fillColor.setAlpha(240); // Slightly transparent for overlay effect
    m_textColor = QColor("#e4e6eb"); // Text color
    
    setStyleSheet(
      QStringLiteral("QLabel { "
                     "color: %1; "
                     "font-size: 10pt; "
                     "background-color: transparent; "
                     "}").arg(m_textColor.name()));

    setMargin(QFontMetrics(qApp->font()).height() / 2);
    QWidget::hide();
}

void OverlayMessage::init(QWidget* parent, const QRect& targetArea)
{
    new OverlayMessage(parent, targetArea);
}

/**
 * @brief Push a message to the message stack.
 * @param msg Message text formatted as rich text
 */
void OverlayMessage::push(const QString& msg)
{
    m_instance->m_messageStack.push(msg);
    m_instance->setText(m_instance->m_messageStack.top());
    setVisibility(true);
}

void OverlayMessage::pop()
{
    if (m_instance->m_messageStack.size() > 1) {
        m_instance->m_messageStack.pop();
    }

    m_instance->setText(m_instance->m_messageStack.top());
    setVisibility(m_instance->m_messageStack.size() > 1);
}

void OverlayMessage::setVisibility(bool visible)
{
    m_instance->updateGeometry();
    m_instance->setVisible(visible);
}

OverlayMessage* OverlayMessage::instance()
{
    return m_instance;
}

void OverlayMessage::pushKeyMap(const QList<QPair<QString, QString>>& map)
{
    push(compileFromKeyMap(map));
}

/**
 * @brief Compile a message from a set of shortcuts and descriptions.
 * @param map List of (shortcut, description) pairs
 */
QString OverlayMessage::compileFromKeyMap(
  const QList<QPair<QString, QString>>& map)
{
    QString str = QStringLiteral("<table>");
    for (const auto& pair : map) {
        str += QStringLiteral("<tr>"
                              "<td align=\"right\"><b>%1 </b></td>"
                              "<td align=\"left\">&nbsp;&nbsp;%2</td>"
                              "</tr>")
                 .arg(pair.first, pair.second);
    }
    str += QStringLiteral("</table>");
    return str;
}

void OverlayMessage::paintEvent(QPaintEvent* e)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    painter.setBrush(QBrush(m_fillColor, Qt::SolidPattern));
    // Dark theme border color
    QColor borderColor("#1f2a44");
    painter.setPen(QPen(borderColor, 1.5));
    float margin = painter.pen().widthF();
    painter.drawRoundedRect(
      rect() - QMarginsF(margin, margin, margin, margin), 4, 4);

    return QLabel::paintEvent(e);
}

QRect OverlayMessage::boundingRect() const
{
    QRect geom = QRect(QPoint(), sizeHint());
    geom.moveCenter(m_targetArea.center());
    return geom;
}

void OverlayMessage::updateGeometry()
{
    setGeometry(boundingRect());
    QLabel::updateGeometry();
}

OverlayMessage* OverlayMessage::m_instance = nullptr;
