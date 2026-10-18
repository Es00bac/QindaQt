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
  connect(&window, &QQuickWindow::devicePixelRatioChanged, this, &DisplayTelemetry::changed);
  connect(&window, &QQuickWindow::widthChanged, this, &DisplayTelemetry::changed);
  connect(&window, &QQuickWindow::heightChanged, this, &DisplayTelemetry::changed);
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
QVariantMap DisplayTelemetry::bufferReadings(QSize windowSize, qreal effectiveDpr) {
  if (windowSize.isEmpty() || !std::isfinite(effectiveDpr) || effectiveDpr <= 0 ||
      windowSize.width() * effectiveDpr > 65536 || windowSize.height() * effectiveDpr > 65536) return {};
  const auto pixels = windowSize * effectiveDpr;
  return {{"bufferWidth", pixels.width()}, {"bufferHeight", pixels.height()}, {"renderScale", effectiveDpr}};
}
QVariantMap DisplayTelemetry::readings() const {
  const auto *screen = m_window.screen(); if (!screen) return {};
  // AGENT-GUARD: QScreen's rounded DPR is neither the physical output scale
  // nor this view's buffer scale. Use the window's effective DPR and size
  // (observed 1280x720 -> 1600x900 at 1.25 while QScreen reports DPR 2).
  // Physical mode/scale still require a current matching Display1 output.
  QVariantMap result;
  if (m_display && m_display->state() == DisplayClient::ClientState::Ready && m_display->hasSnapshot())
    result = modeReadings(*m_display->snapshot(), screen->name());
  result.insert("name", screen->name());
  result.insert(bufferReadings(m_window.size(), m_window.effectiveDevicePixelRatio()));
  result.insert("logicalDpi", screen->logicalDotsPerInch());
  if (m_measured) result.insert("renderFramesPerSecond", m_fps);
  const auto refresh = screen->refreshRate();
  if (std::isfinite(refresh) && refresh > 0) result.insert("qtRefreshHertz", refresh);
  return result;
}
}
