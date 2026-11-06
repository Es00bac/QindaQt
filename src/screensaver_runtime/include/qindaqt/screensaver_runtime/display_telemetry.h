// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <QObject>
#include <QElapsedTimer>
#include <QPointer>
#include <QTimer>
#include <QVariantMap>
#include <qindaqt/services/display_protocol/display_types.h>
class QScreen;
class QQuickWindow;
namespace QindaQt::DisplayClient { class Client; }
namespace QindaQt::Screensaver {
// Borrows its output window/screen and the optional process-scoped Display1
// client (which must outlive the window). Physical mode/scale come from the
// exact connector in a current Display1 snapshot, not Qt's render buffer.
// FPS is measured frame swaps, distinct from advertised refresh. Never invents a presentation or
// power-mode receipt. Parent to the view so it dies before its QML context.
class DisplayTelemetry final : public QObject {
  Q_OBJECT
  Q_PROPERTY(QVariantMap readings READ readings NOTIFY changed)
public:
  explicit DisplayTelemetry(QQuickWindow &window, DisplayClient::Client *display = nullptr);
  QVariantMap readings() const;
  static QVariantMap bufferReadings(QSize windowSize, qreal effectiveDevicePixelRatio);
  static QVariantMap modeReadings(const Display::Snapshot &snapshot, const QString &connector);
Q_SIGNALS:
  void changed();
private:
  QQuickWindow &m_window;
  DisplayClient::Client *m_display;
  QTimer m_timer;
  QElapsedTimer m_elapsed;
  quint64 m_frames = 0;
  double m_fps = 0;
  bool m_measured = false;
};
}
