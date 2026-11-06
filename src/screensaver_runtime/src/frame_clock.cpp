// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qindaqt/screensaver_runtime/frame_clock.h>
namespace QindaQt::Screensaver {
FrameClock::FrameClock(QObject *parent) : QObject(parent) {
  m_next.setSingleShot(true);
  m_next.setTimerType(Qt::PreciseTimer);
  connect(&m_next, &QTimer::timeout, this, [this] {
    if (!m_active) return;
    m_lastAdvance = m_elapsed.elapsed();
    m_seconds = double(m_lastAdvance) / 1000.0; Q_EMIT advanced();
  });
}
void FrameClock::configure(bool active, int framesPerSecond) {
  m_interval = qMax(16, 1000 / qBound(10, framesPerSecond, 60));
  if (m_active == active) return;
  m_active = active; m_next.stop();
  if (active) { m_elapsed.start(); m_lastAdvance = 0; m_seconds = 0; Q_EMIT advanced(); }
}
void FrameClock::framePresented() {
  if (m_active && !m_next.isActive())
    m_next.start(int(qMax(qint64(0), m_lastAdvance + m_interval - m_elapsed.elapsed())));
}
}
