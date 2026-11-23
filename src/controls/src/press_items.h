// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <QColor>
#include <QQuickPaintedItem>
#include <QtQml/qqmlregistration.h>

namespace QindaQt::Controls {

// Graphic-press floating plate (Kinetica, ADR-0466): crisp 2px ink outline,
// solid hard-edge diagonal offset block shadow drawn inside item bounds (never
// clipped by Wayland layer surfaces), optional procedural Risograph halftone
// dot-matrix corner screening, and optional tri-color registration accent strip.
class PressPlate : public QQuickPaintedItem {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QColor fill READ fill WRITE setFill NOTIFY changed)
    Q_PROPERTY(QColor inkColor READ inkColor WRITE setInkColor NOTIFY changed)
    Q_PROPERTY(QColor shadowColor READ shadowColor WRITE setShadowColor NOTIFY changed)
    Q_PROPERTY(QColor accentColor READ accentColor WRITE setAccentColor NOTIFY changed)
    Q_PROPERTY(QColor secondaryAccent READ secondaryAccent WRITE setSecondaryAccent NOTIFY changed)
    Q_PROPERTY(QColor tertiaryAccent READ tertiaryAccent WRITE setTertiaryAccent NOTIFY changed)
    Q_PROPERTY(qreal radius READ radius WRITE setRadius NOTIFY changed)
    Q_PROPERTY(qreal borderWidth READ borderWidth WRITE setBorderWidth NOTIFY changed)
    Q_PROPERTY(qreal shadowOffset READ shadowOffset WRITE setShadowOffset NOTIFY changed)
    Q_PROPERTY(bool halftone READ halftone WRITE setHalftone NOTIFY changed)
    Q_PROPERTY(bool pressed READ pressed WRITE setPressed NOTIFY changed)
    Q_PROPERTY(QString registrationEdge READ registrationEdge WRITE setRegistrationEdge NOTIFY changed)

public:
    explicit PressPlate(QQuickItem *parent = nullptr);

    QColor fill() const { return m_fill; }
    QColor inkColor() const { return m_inkColor; }
    QColor shadowColor() const { return m_shadowColor; }
    QColor accentColor() const { return m_accentColor; }
    QColor secondaryAccent() const { return m_secondaryAccent; }
    QColor tertiaryAccent() const { return m_tertiaryAccent; }
    qreal radius() const { return m_radius; }
    qreal borderWidth() const { return m_borderWidth; }
    qreal shadowOffset() const { return m_shadowOffset; }
    bool halftone() const { return m_halftone; }
    bool pressed() const { return m_pressed; }
    QString registrationEdge() const { return m_registrationEdge; }

    void setFill(const QColor &value);
    void setInkColor(const QColor &value);
    void setShadowColor(const QColor &value);
    void setAccentColor(const QColor &value);
    void setSecondaryAccent(const QColor &value);
    void setTertiaryAccent(const QColor &value);
    void setRadius(qreal value);
    void setBorderWidth(qreal value);
    void setShadowOffset(qreal value);
    void setHalftone(bool value);
    void setPressed(bool value);
    void setRegistrationEdge(const QString &value);

    void paint(QPainter *painter) override;

Q_SIGNALS:
    void changed();

private:
    QColor m_fill{QStringLiteral("#101742")};
    QColor m_inkColor{QStringLiteral("#6E82FF")};
    QColor m_shadowColor{QStringLiteral("#030516")};
    QColor m_accentColor{QStringLiteral("#FF527B")};
    QColor m_secondaryAccent{QStringLiteral("#CEFF3A")};
    QColor m_tertiaryAccent{QStringLiteral("#38F2FF")};
    qreal m_radius = 6.0;
    qreal m_borderWidth = 2.0;
    qreal m_shadowOffset = 4.0;
    bool m_halftone = true;
    bool m_pressed = false;
    QString m_registrationEdge{QStringLiteral("left")};
};

// Graphic-press registration divider with crisp ink rule and central crosshair mark.
class PressDivider : public QQuickPaintedItem {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QColor inkColor READ inkColor WRITE setInkColor NOTIFY changed)
    Q_PROPERTY(QColor accentColor READ accentColor WRITE setAccentColor NOTIFY changed)
    Q_PROPERTY(bool vertical READ vertical WRITE setVertical NOTIFY changed)

public:
    explicit PressDivider(QQuickItem *parent = nullptr);

    QColor inkColor() const { return m_inkColor; }
    QColor accentColor() const { return m_accentColor; }
    bool vertical() const { return m_vertical; }

    void setInkColor(const QColor &value);
    void setAccentColor(const QColor &value);
    void setVertical(bool value);

    void paint(QPainter *painter) override;

Q_SIGNALS:
    void changed();

private:
    QColor m_inkColor{QStringLiteral("#6E82FF")};
    QColor m_accentColor{QStringLiteral("#CEFF3A")};
    bool m_vertical = false;
};

} // namespace QindaQt::Controls
