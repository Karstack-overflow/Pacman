#include "Button.h"

#include "Darstellung.h"

#include <QCursor>
#include <QGraphicsSceneMouseEvent>
#include <QPainter>

Button::Button(const QString& name, QGraphicsItem* parent)
    : QGraphicsObject(parent)
    , m_text(name)
{
    setAcceptHoverEvents(true);
    setCursor(Qt::PointingHandCursor);
}

void Button::setzeText(const QString& text)
{
    m_text = text;
    update();
}

void Button::setzeAusgewaehlt(bool ausgewaehlt)
{
    m_ausgewaehlt = ausgewaehlt;
    update();
}

void Button::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*)
{
    painter->setPen(QPen(farben::wand, 2));
    painter->setBrush(m_ausgewaehlt ? farben::wand : farben::hintergrund);
    painter->drawRoundedRect(boundingRect().adjusted(1, 1, -1, -1), 12, 12);

    painter->setFont(schrift(24));
    painter->setPen(m_ausgewaehlt ? farben::pacman : farben::text);
    painter->drawText(boundingRect(), Qt::AlignCenter, m_text);
}

void Button::mousePressEvent(QGraphicsSceneMouseEvent* event)
{
    // Annehmen, sonst kommt das Loslassen nicht an
    event->setAccepted(event->button() == Qt::LeftButton);
}

void Button::mouseReleaseEvent(QGraphicsSceneMouseEvent* event)
{
    if (boundingRect().contains(event->pos()))
        emit clicked();
}

void Button::hoverEnterEvent(QGraphicsSceneHoverEvent*)
{
    emit betreten();
}
