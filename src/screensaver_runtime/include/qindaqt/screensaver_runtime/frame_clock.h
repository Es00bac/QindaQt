// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <QObject>
#include <QElapsedTimer>
#include <QTimer>
namespace QindaQt::Screensaver {
// Advances only after a real output has swapped a frame. One coalesced shot
// caps the rate for all windows; absent compositor frame callbacks naturally
// stop the clock, including DPMS off. Telemetry has its own 1 Hz worker.
class FrameClock final : public QObject {
  Q_OBJECT
  Q_PROPERTY(double seconds READ seconds NOTIFY advanced)
public:
  explicit FrameClock(QObject *parent = nullptr);
  double seconds() const { return m_seconds; }
  void configure(bool active, int framesPerSecond);
  void framePresented();
Q_SIGNALS:
  void advanced();
private:
  QElapsedTimer m_elapsed;
  QTimer m_next;
  double m_seconds = 0;
  int m_interval = 33;
  qint64 m_lastAdvance = 0;
  bool m_active = false;
};
}
