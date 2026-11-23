// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <QColor>
#include <QQuickPaintedItem>

// Painted surfaces for Urushi Lacquer Inlay dressing (ADR-0465). Holds no
// palette authority: every color comes from QST-1 tokens passed by the host.
// C++ painted items keep QindaQt.Controls free of QtQuick.Shapes.
namespace QindaQt::Controls {

class InlayPlateItem : public QQuickPaintedItem {
    Q_OBJECT
    QML_NAMED_ELEMENT(InlayPlate)
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY changed)
    Q_PROPERTY(QColor borderColor READ borderColor WRITE setBorderColor NOTIFY changed)
    Q_PROPERTY(qreal borderWidth READ borderWidth WRITE setBorderWidth NOTIFY changed)
    Q_PROPERTY(qreal radius READ radius WRITE setRadius NOTIFY changed)
    Q_PROPERTY(QColor sheenColor READ sheenColor WRITE setSheenColor NOTIFY changed)
    Q_PROPERTY(QColor insetColor READ insetColor WRITE setInsetColor NOTIFY changed)
    Q_PROPERTY(qreal insetMargin READ insetMargin WRITE setInsetMargin NOTIFY changed)
    Q_PROPERTY(QColor inlayColor READ inlayColor WRITE setInlayColor NOTIFY changed)
    Q_PROPERTY(qreal inlayWidth READ inlayWidth WRITE setInlayWidth NOTIFY changed)
    Q_PROPERTY(Edge inlayEdge READ inlayEdge WRITE setInlayEdge NOTIFY changed)
public:
    enum Edge { LeftEdge, TopEdge, RightEdge, BottomEdge };
    Q_ENUM(Edge)

    explicit InlayPlateItem(QQuickItem *parent = nullptr);

    QColor color() const { return m_color; }
    QColor borderColor() const { return m_borderColor; }
    qreal borderWidth() const { return m_borderWidth; }
    qreal radius() const { return m_radius; }
    QColor sheenColor() const { return m_sheenColor; }
    QColor insetColor() const { return m_insetColor; }
    qreal insetMargin() const { return m_insetMargin; }
    QColor inlayColor() const { return m_inlayColor; }
    qreal inlayWidth() const { return m_inlayWidth; }
    Edge inlayEdge() const { return m_inlayEdge; }

    void setColor(const QColor &value);
    void setBorderColor(const QColor &value);
    void setBorderWidth(qreal value);
    void setRadius(qreal value);
    void setSheenColor(const QColor &value);
    void setInsetColor(const QColor &value);
    void setInsetMargin(qreal value);
    void setInlayColor(const QColor &value);
    void setInlayWidth(qreal value);
    void setInlayEdge(Edge value);

    void paint(QPainter *painter) override;

Q_SIGNALS:
    void changed();

private:
    QColor m_color{Qt::transparent};
    QColor m_borderColor{Qt::transparent};
    qreal m_borderWidth = 0.0;
    qreal m_radius = 10.0;
    QColor m_sheenColor{Qt::transparent};
    QColor m_insetColor{Qt::transparent};
    qreal m_insetMargin = 2.0;
    QColor m_inlayColor{Qt::transparent};
    qreal m_inlayWidth = 2.0;
    Edge m_inlayEdge = BottomEdge;
};

// A tapered metallic filigree hairline with a tiny diamond knot at its center.
class InlayDividerItem : public QQuickPaintedItem {
    Q_OBJECT
    QML_NAMED_ELEMENT(InlayDivider)
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY changed)
    Q_PROPERTY(Qt::Orientation orientation READ orientation WRITE setOrientation NOTIFY changed)
    Q_PROPERTY(bool knot READ knot WRITE setKnot NOTIFY changed)
public:
    explicit InlayDividerItem(QQuickItem *parent = nullptr);

    QColor color() const { return m_color; }
    Qt::Orientation orientation() const { return m_orientation; }
    bool knot() const { return m_knot; }

    void setColor(const QColor &value);
    void setOrientation(Qt::Orientation value);
    void setKnot(bool value);

    void paint(QPainter *painter) override;

Q_SIGNALS:
    void changed();

private:
    QColor m_color{Qt::transparent};
    Qt::Orientation m_orientation = Qt::Horizontal;
    bool m_knot = true;
};

} // namespace QindaQt::Controls
