#pragma once

#include <QGraphicsObject>

class Button : public QGraphicsObject {
    Q_OBJECT

public:
    explicit Button(const QString& name, QGraphicsItem* parent = nullptr);

    void setzeText(const QString& text);
    void setzeAusgewaehlt(bool ausgewaehlt);   // Auswahl mit der Tastatur

    QRectF boundingRect() const override { return { 0, 0, 260, 54 }; }
    void paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) override;

signals:
    void clicked();
    void betreten();

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent* event) override;
    void hoverEnterEvent(QGraphicsSceneHoverEvent* event) override;

private:
    QString m_text;
    bool m_ausgewaehlt = false;
};
