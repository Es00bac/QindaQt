// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qindaqt/screensaver_runtime/display_telemetry.h>
#include <QQuickWindow>
#include <QScreen>
#include <qindaqt/services/display_client/client.h>
#include <cmath>
namespace QindaQt::Screensaver {
DisplayTelemetry::DisplayTelemetry(QQuickWindow &window, DisplayClient::Client *display)
    : QObject(&window), m_window(window), m_display(display) {
  m_elapsed.start(); m_timer.setInterval(1000);
  connect(&window, &QQuickWindow::frameSwapped, this, [this] { ++m_frames; });
  connect(&window, &QQuickWindow::screenChanged, this, &DisplayTelemetry::changed);
  if (display) {
    connect(display, &DisplayClient::Client::snapshotChanged, this, &DisplayTelemetry::changed);
    connect(display, &DisplayClient::Client::stateChanged, this, &DisplayTelemetry::changed);
  }
  connect(&m_timer, &QTimer::timeout, this, [this] {
    const auto elapsed = m_elapsed.restart();
    if (elapsed > 0) m_fps = double(m_frames) * 1000.0 / double(elapsed);
    m_measured = true; m_frames = 0; Q_EMIT changed();
  });
  m_timer.start();
}
QVariantMap DisplayTelemetry::modeReadings(const Display::Snapshot &snapshot, const QString &connector) {
  if (!snapshot.wireValid || connector.isEmpty()) return {};
  const Display::Output *match = nullptr;
  for (const auto &output : snapshot.outputs) if (output.connectorName == connector && output.enabled) {
    if (match) return {}; // Never guess between ambiguous outputs.
    match = &output;
  }
  if (!match || !match->wireValid) return {};
  for (const auto &mode : match->modes) if (mode.id == match->modeId && !mode.id.isEmpty())
    return {{"width", mode.pixelSize.width()}, {"height", mode.pixelSize.height()},
        {"refreshHertz", double(mode.refreshMilliHertz) / 1000.0}, {"scale", match->scale}};
  return {};
}
QVariantMap DisplayTelemetry::readings() const {
  const auto *screen = m_window.screen(); if (!screen) return {};
  const auto pixels = screen->size() * screen->devicePixelRatio();
  // AGENT-GUARD: on fractional Wayland scaling Qt can round its render DPR
  // up to 2 while the physical output is 1.25. size*DPR is a render buffer,
  // NOT the monitor mode (actual laptop: 3072x1728 buffer, 1920x1080 output).
  // Physical mode/scale come only from the matching current Display1 output.
  QVariantMap result;
  if (m_display && m_display->state() == DisplayClient::ClientState::Ready && m_display->hasSnapshot())
    result = modeReadings(*m_display->snapshot(), screen->name());
  result.insert("name", screen->name());
  result.insert("bufferWidth", pixels.width()); result.insert("bufferHeight", pixels.height());
  result.insert("renderScale", screen->devicePixelRatio());
  result.insert("logicalDpi", screen->logicalDotsPerInch());
  if (m_measured) result.insert("renderFramesPerSecond", m_fps);
  const auto refresh = screen->refreshRate();
  if (std::isfinite(refresh) && refresh > 0) result.insert("qtRefreshHertz", refresh);
  return result;
}
}
