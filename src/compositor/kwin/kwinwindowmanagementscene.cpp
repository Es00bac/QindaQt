// SPDX-License-Identifier: GPL-3.0-or-later
// Read-only DescribeScene listing (ADR-0462). Split from the runtime so the
// scene schema, bounds and sanitation live in one cohesive unit.
#include "kwinhybridsession.h"
#include "kwinwindowmanagementruntime.h"
#include "managedwindowregistry.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QSet>
#include <cmath>
#include <qindaqt/hybrid/windowtopology.h>
#include <wayland/clientconnection.h>
#include <wayland/surface.h>
#include <window.h>
#include <workspace.h>
namespace QindaQt::Compositor::KWinIntegration {
namespace {
// AGENT-CONTRACT: bounds mirror wiki window-management-commands.md "Scene
// description"; the voice provider relies on the reply staying under 64 KiB.
constexpr int MaxWindows = 64;
constexpr int MaxContainers = 32;
constexpr int MaxTabs = 32;
constexpr int MaxWindowIds = 32;
constexpr qsizetype MaxString = 128;
constexpr qsizetype MaxBytes = 60 * 1024;

QString clean(const QString &input, bool &truncated) {
  QString out;
  out.reserve(qMin(input.size(), MaxString));
  for (const QChar c : input)
    if (c.category() != QChar::Other_Control)
      out.append(c);
  if (out.size() > MaxString) {
    qsizetype n = MaxString;
    if (out[n - 1].isHighSurrogate())
      --n;
    out.truncate(n);
    truncated = true;
  }
  return out;
}
double unit(double value) {
  return std::round(std::clamp(value, 0.0, 1.0) * 1000.0) / 1000.0;
}
void leaves(const Core::LayoutNode &node, QStringList &out) {
  if (node.isLeaf()) {
    out.append(node.windowId());
    return;
  }
  if (node.firstChild())
    leaves(*node.firstChild(), out);
  if (node.secondChild())
    leaves(*node.secondChild(), out);
}
} // namespace

QJsonObject KWinWindowManagementRuntime::describe() const {
  if (!m_session.ready() || !KWin::workspace())
    return {};
  bool truncated = false;
  const auto provider = m_providerPid ? m_providerPid() : std::nullopt;
  const auto *active = KWin::workspace()->activeWindow();
  QJsonArray windows;
  QSet<QString> listed;
  QString activeWindowId;
  for (const auto &id : m_registry.windowIds()) {
    const auto *window = m_registry.window(id);
    if (!window || window->isDeleted() || !window->isNormalWindow())
      continue;
    const auto *surface = window->surface();
    if (provider && surface && surface->client() &&
        surface->client()->processId() == *provider)
      continue;
    if (windows.size() >= MaxWindows) {
      truncated = true;
      break;
    }
    const auto area =
        KWin::workspace()->clientArea(KWin::MaximizeArea, window);
    const auto frame = window->frameGeometry();
    QJsonArray region{0, 0, 0, 0};
    if (area.width() > 0 && area.height() > 0)
      region = {unit((frame.x() - area.x()) / area.width()),
                unit((frame.y() - area.y()) / area.height()),
                unit(frame.width() / area.width()),
                unit(frame.height() / area.height())};
    const auto desktop = window->desktopFileName();
    const bool isActive = window == active;
    if (isActive)
      activeWindowId = id;
    listed.insert(id);
    windows.append(QJsonObject{
        {QStringLiteral("id"), clean(id, truncated)},
        {QStringLiteral("title"), clean(window->caption(), truncated)},
        {QStringLiteral("appId"),
         clean(desktop.isEmpty() ? window->resourceClass() : desktop,
               truncated)},
        {QStringLiteral("containerId"),
         clean(m_registry.owner(id), truncated)},
        {QStringLiteral("output"),
         clean(window->output() ? window->output()->name() : QString{},
               truncated)},
        {QStringLiteral("active"), isActive},
        {QStringLiteral("minimized"), window->isMinimized()},
        {QStringLiteral("fullscreen"), window->isFullScreen()},
        {QStringLiteral("region"), region}});
  }
  QJsonArray containers;
  QString activeContainerId;
  if (!activeWindowId.isEmpty())
    activeContainerId = m_registry.owner(activeWindowId);
  for (const auto &entry : m_session.publicContainers()) {
    if (containers.size() >= MaxContainers) {
      truncated = true;
      break;
    }
    const auto row = entry.toObject();
    const auto id = row.value(QStringLiteral("id")).toString();
    const auto snapshot = m_session.publicSnapshot(id);
    const auto container =
        snapshot ? Core::WindowContainer::fromJson(
                       snapshot->value(QStringLiteral("snapshot")).toObject())
                 : std::nullopt;
    if (!container)
      continue;
    QJsonArray tabs;
    qsizetype index = 0, activeTab = 0;
    for (const auto &page : container->pages()) {
      ++index;
      if (page.id() == container->activePageId())
        activeTab = index;
      if (tabs.size() >= MaxTabs) {
        truncated = true;
        continue;
      }
      QStringList ids, kept;
      leaves(page.root(), ids);
      for (const auto &leaf : ids)
        if (listed.contains(leaf))
          kept.append(leaf);
      if (kept.size() > MaxWindowIds) {
        kept = kept.mid(0, MaxWindowIds);
        truncated = true;
      }
      QJsonArray windowIds;
      for (const auto &leaf : kept)
        windowIds.append(clean(leaf, truncated));
      tabs.append(QJsonObject{
          {QStringLiteral("index"), int(index)},
          {QStringLiteral("name"), clean(page.displayName(), truncated)},
          {QStringLiteral("windowIds"), windowIds}});
    }
    containers.append(QJsonObject{
        {QStringLiteral("id"), clean(id, truncated)},
        {QStringLiteral("name"),
         clean(row.value(QStringLiteral("displayName")).toString(),
               truncated)},
        {QStringLiteral("renamed"),
         !row.value(QStringLiteral("name")).toString().isEmpty()},
        {QStringLiteral("shaded"),
         row.value(QStringLiteral("shaded")).toBool()},
        {QStringLiteral("activeTab"), int(activeTab)},
        {QStringLiteral("tabs"), tabs}});
  }
  QJsonObject scene{
      {QStringLiteral("activeWindowId"), clean(activeWindowId, truncated)},
      {QStringLiteral("activeContainerId"),
       clean(activeContainerId, truncated)},
      {QStringLiteral("windows"), windows},
      {QStringLiteral("containers"), containers},
      {QStringLiteral("truncated"), truncated}};
  // Hard byte ceiling: shed trailing containers, then windows, until it fits.
  while (QJsonDocument(scene).toJson(QJsonDocument::Compact).size() >
         MaxBytes) {
    if (!containers.isEmpty())
      containers.removeLast();
    else if (!windows.isEmpty())
      windows.removeLast();
    else
      break;
    scene.insert(QStringLiteral("windows"), windows);
    scene.insert(QStringLiteral("containers"), containers);
    scene.insert(QStringLiteral("truncated"), true);
  }
  return scene;
}
} // namespace QindaQt::Compositor::KWinIntegration
