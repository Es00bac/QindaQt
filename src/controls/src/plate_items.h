// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <QColor>
#include <QQuickPaintedItem>
#include <QtQml/qqmlregistration.h>

namespace QindaQt::Controls {

// AGENT-NOTE: Cut-corner ("workshop issue") surface vocabulary, ADR-0455.
// These are presentation-only painted items: they hold no state, read no
// tokens and know no theme. The caller passes every color, so the Controls
// rule that QST-1 is the only palette authority is kept by the QML that
// instantiates them. They are C++ because the Controls import allowlist
// excludes QtQuick.Shapes and a cut corner cannot be a Rectangle.

// A filled plate whose chosen corners are cut at 45 degrees, with an optional
// outline, an optional fine line inset from the edge, and an optional solid
// stripe along one edge (the "livery stripe" that marks the item in use).
class ChamferPlateItem : public QQuickPaintedItem {
    Q_OBJECT
    QML_NAMED_ELEMENT(ChamferPlate)
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY changed)
    Q_PROPERTY(QColor borderColor READ borderColor WRITE setBorderColor NOTIFY changed)
    Q_PROPERTY(qreal borderWidth READ borderWidth WRITE setBorderWidth NOTIFY changed)
    Q_PROPERTY(qreal chamfer READ chamfer WRITE setChamfer NOTIFY changed)
    Q_PROPERTY(Corners corners READ corners WRITE setCorners NOTIFY changed)
    Q_PROPERTY(QColor insetColor READ insetColor WRITE setInsetColor NOTIFY changed)
    Q_PROPERTY(qreal insetMargin READ insetMargin WRITE setInsetMargin NOTIFY changed)
    Q_PROPERTY(QColor stripeColor READ stripeColor WRITE setStripeColor NOTIFY changed)
    Q_PROPERTY(qreal stripeWidth READ stripeWidth WRITE setStripeWidth NOTIFY changed)
    Q_PROPERTY(Edge stripeEdge READ stripeEdge WRITE setStripeEdge NOTIFY changed)
public:
    enum Corner {
        NoCorner = 0x0,
        TopLeft = 0x1,
        TopRight = 0x2,
        BottomLeft = 0x4,
        BottomRight = 0x8,
        // The plate's signature: the two opposite corners of an issued plate.
        Issued = TopLeft | BottomRight,
        AllCorners = TopLeft | TopRight | BottomLeft | BottomRight
    };
    Q_DECLARE_FLAGS(Corners, Corner)
    Q_FLAG(Corners)
    enum Edge { LeftEdge, TopEdge, RightEdge, BottomEdge };
    Q_ENUM(Edge)

    explicit ChamferPlateItem(QQuickItem *parent = nullptr);

    QColor color() const { return m_color; }
    QColor borderColor() const { return m_borderColor; }
    qreal borderWidth() const { return m_borderWidth; }
    qreal chamfer() const { return m_chamfer; }
    Corners corners() const { return m_corners; }
    QColor insetColor() const { return m_insetColor; }
    qreal insetMargin() const { return m_insetMargin; }
    QColor stripeColor() const { return m_stripeColor; }
    qreal stripeWidth() const { return m_stripeWidth; }
    Edge stripeEdge() const { return m_stripeEdge; }

    void setColor(const QColor &value);
    void setBorderColor(const QColor &value);
    void setBorderWidth(qreal value);
    void setChamfer(qreal value);
    void setCorners(Corners value);
    void setInsetColor(const QColor &value);
    void setInsetMargin(qreal value);
    void setStripeColor(const QColor &value);
    void setStripeWidth(qreal value);
    void setStripeEdge(Edge value);

    void paint(QPainter *painter) override;

Q_SIGNALS:
    void changed();

private:
    QColor m_color{Qt::transparent};
    QColor m_borderColor{Qt::transparent};
    qreal m_borderWidth = 0.0;
    qreal m_chamfer = 6.0;
    Corners m_corners{Issued};
    QColor m_insetColor{Qt::transparent};
    qreal m_insetMargin = 3.0;
    QColor m_stripeColor{Qt::transparent};
    qreal m_stripeWidth = 3.0;
    Edge m_stripeEdge = LeftEdge;
};
Q_DECLARE_OPERATORS_FOR_FLAGS(ChamferPlateItem::Corners)

// A divider that reads as a repair, not a rule: one hairline with a few short
// stitches crossing it at its start.
class StitchSeamItem : public QQuickPaintedItem {
    Q_OBJECT
    QML_NAMED_ELEMENT(StitchSeam)
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY changed)
    Q_PROPERTY(Qt::Orientation orientation READ orientation WRITE setOrientation NOTIFY changed)
    Q_PROPERTY(int stitches READ stitches WRITE setStitches NOTIFY changed)
    Q_PROPERTY(qreal stitchGap READ stitchGap WRITE setStitchGap NOTIFY changed)
public:
    explicit StitchSeamItem(QQuickItem *parent = nullptr);
    QColor color() const { return m_color; }
    Qt::Orientation orientation() const { return m_orientation; }
    int stitches() const { return m_stitches; }
    qreal stitchGap() const { return m_stitchGap; }
    void setColor(const QColor &value);
    void setOrientation(Qt::Orientation value);
    void setStitches(int value);
    void setStitchGap(qreal value);
    void paint(QPainter *painter) override;
Q_SIGNALS:
    void changed();
private:
    QColor m_color{Qt::transparent};
    Qt::Orientation m_orientation = Qt::Horizontal;
    int m_stitches = 3;
    qreal m_stitchGap = 4.0;
};

// The body of an embossed label-maker tape: a strip whose two ends are
// notched, with a faint raised edge. The caller lays its own text on top.
class LabelTapeItem : public QQuickPaintedItem {
    Q_OBJECT
    QML_NAMED_ELEMENT(LabelTape)
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY changed)
    Q_PROPERTY(QColor edgeColor READ edgeColor WRITE setEdgeColor NOTIFY changed)
    Q_PROPERTY(qreal notch READ notch WRITE setNotch NOTIFY changed)
public:
    explicit LabelTapeItem(QQuickItem *parent = nullptr);
    QColor color() const { return m_color; }
    QColor edgeColor() const { return m_edgeColor; }
    qreal notch() const { return m_notch; }
    void setColor(const QColor &value);
    void setEdgeColor(const QColor &value);
    void setNotch(qreal value);
    void paint(QPainter *painter) override;
Q_SIGNALS:
    void changed();
private:
    QColor m_color{Qt::transparent};
    QColor m_edgeColor{Qt::transparent};
    qreal m_notch = 3.0;
};

}
