// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <QObject>
#include <QElapsedTimer>
#include <QPointer>
#include <QTimer>
#include <QVariantMap>
class QScreen;
class QQuickWindow;
namespace QindaQt::Screensaver {
// Borrows its own output window/screen. FPS is measured frame swaps, distinct
// from the screen's advertised refresh rate. Never invents a presentation or
// power-mode receipt. Parent to the view so it dies before its QML context.
class DisplayTelemetry final : public QObject {
  Q_OBJECT
  Q_PROPERTY(QVariantMap readings READ readings NOTIFY changed)
public:
  explicit DisplayTelemetry(QQuickWindow &window);
  QVariantMap readings() const;
Q_SIGNALS:
  void changed();
private:
  QQuickWindow &m_window;
  QTimer m_timer;
  QElapsedTimer m_elapsed;
  quint64 m_frames = 0;
  double m_fps = 0;
  bool m_measured = false;
};
}
