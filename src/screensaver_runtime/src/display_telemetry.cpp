// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qindaqt/screensaver_runtime/display_telemetry.h>
#include <QQuickWindow>
#include <QScreen>
#include <cmath>
namespace QindaQt::Screensaver {
DisplayTelemetry::DisplayTelemetry(QQuickWindow &window) : QObject(&window), m_window(window) {
  m_elapsed.start(); m_timer.setInterval(1000);
  connect(&window, &QQuickWindow::frameSwapped, this, [this] { ++m_frames; });
  connect(&window, &QQuickWindow::screenChanged, this, &DisplayTelemetry::changed);
  connect(&m_timer, &QTimer::timeout, this, [this] {
    const auto elapsed = m_elapsed.restart();
    if (elapsed > 0) m_fps = double(m_frames) * 1000.0 / double(elapsed);
    m_measured = true; m_frames = 0; Q_EMIT changed();
  });
  m_timer.start();
}
QVariantMap DisplayTelemetry::readings() const {
  const auto *screen = m_window.screen(); if (!screen) return {};
  const auto pixels = screen->size() * screen->devicePixelRatio();
  QVariantMap result{{"name", screen->name()}, {"width", pixels.width()}, {"height", pixels.height()},
      {"scale", screen->devicePixelRatio()}, {"logicalDpi", screen->logicalDotsPerInch()}};
  if (m_measured) result.insert("renderFramesPerSecond", m_fps);
  const auto refresh = screen->refreshRate();
  if (std::isfinite(refresh) && refresh > 0) result.insert("refreshHertz", refresh);
  return result;
}
}
