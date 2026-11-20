// SPDX-License-Identifier: GPL-3.0-or-later
// Read-only DescribeScene listing (ADR-0462). Split from the runtime so the
// scene schema, bounds and sanitation live in one cohesive unit.
#include "kwinhybridsession.h"
#include "kwinwindowmanagementruntime.h"
#include "managedwindowregistry.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>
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

// Titles are untrusted text that reaches an LLM prompt: controls become one
// space, format characters (bidi overrides) vanish, space runs collapse.
QString clean(const QString &input, bool &truncated) {
  QString out;
  out.reserve(qMin(input.size(), MaxString));
  for (const QChar c : input) {
    if (c.category() == QChar::Other_Format)
      continue;
    const bool space = c.category() == QChar::Other_Control || c.isSpace();
    if (space) {
      if (!out.isEmpty() && !out.endsWith(u' '))
        out.append(u' ');
    } else {
      out.append(c);
    }
  }
  if (out.endsWith(u' '))
    out.chop(1);
  if (out.size() > MaxString) {
    qsizetype n = MaxString;
    if (out[n - 1].isHighSurrogate())
      --n;
    out.truncate(n);
    truncated = true;
  }
  return out;
}
// Bus name / object path shape check; anything else is reported as no menu.
bool menuAddress(const QString &service, const QString &path) {
  static const QRegularExpression name(QStringLiteral(
      "^(:[0-9A-Za-z_-]+(\\.[0-9A-Za-z_-]+)+|[A-Za-z_-][0-9A-Za-z_-]*"
      "(\\.[0-9A-Za-z_-]+)+)$"));
  static const QRegularExpression object(
      QStringLiteral("^/([0-9A-Za-z_]+(/[0-9A-Za-z_]+)*)?$"));
  return service.size() <= 255 && path.size() <= 255 &&
         name.match(service).hasMatch() && object.match(path).hasMatch();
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
  const auto activeId = active ? m_registry.windowId(active) : QString{};
  const auto publicRows = m_session.publicContainers();
  QHash<QString, QJsonObject> rows;
  for (const auto &entry : publicRows)
    rows.insert(entry.toObject().value(QStringLiteral("id")).toString(),
                entry.toObject());
  // AGENT-GUARD: the active window/container come first so the caps below can
  // never drop the subject of the utterance.
  auto ids = m_registry.windowIds();
  if (!activeId.isEmpty() && ids.removeOne(activeId))
    ids.prepend(activeId);
  QJsonArray windows;
  QSet<QString> listed;
  QString activeWindowId;
  for (const auto &id : ids) {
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
    const auto owner = m_registry.owner(id);
    // AGENT-NOTE: a grouped member's own frame is stale on inactive pages and
    // shaded containers; report the container frame a `place` would set,
    // against the work area that operation uses.
    QRectF frame = window->frameGeometry();
    QRectF area =
        KWin::workspace()->clientArea(KWin::MaximizeArea, window);
    if (!owner.isEmpty()) {
      const auto outer = rows.value(owner)
                             .value(QStringLiteral("outerFrame"))
                             .toObject();
      const auto work = m_session.containerWorkArea(owner);
      if (!outer.isEmpty() && !work.isEmpty()) {
        frame = {outer.value(QStringLiteral("x")).toDouble(),
                 outer.value(QStringLiteral("y")).toDouble(),
                 outer.value(QStringLiteral("width")).toDouble(),
                 outer.value(QStringLiteral("height")).toDouble()};
        area = work;
      } else {
        frame = m_registry.targetFrame(id);
      }
    }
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
    QString menuService = window->applicationMenuServiceName();
    QString menuPath = window->applicationMenuObjectPath();
    if (!menuAddress(menuService, menuPath))
      menuService = menuPath = QString{};
    windows.append(QJsonObject{
        {QStringLiteral("id"), clean(id, truncated)},
        {QStringLiteral("title"), clean(window->caption(), truncated)},
        {QStringLiteral("appId"),
         clean(desktop.isEmpty() ? window->resourceClass() : desktop,
               truncated)},
        {QStringLiteral("containerId"), clean(owner, truncated)},
        {QStringLiteral("output"),
         clean(window->output() ? window->output()->name() : QString{},
               truncated)},
        {QStringLiteral("active"), isActive},
        {QStringLiteral("minimized"), window->isMinimized()},
        {QStringLiteral("fullscreen"), window->isFullScreen()},
        {QStringLiteral("region"), region},
        {QStringLiteral("menuService"), menuService},
        {QStringLiteral("menuPath"), menuPath}});
  }
  const QString activeContainerId =
      activeWindowId.isEmpty() ? QString{} : m_registry.owner(activeWindowId);
  QStringList containerIds;
  for (const auto &entry : publicRows)
    containerIds.append(entry.toObject().value(QStringLiteral("id")).toString());
  if (!activeContainerId.isEmpty() && containerIds.removeOne(activeContainerId))
    containerIds.prepend(activeContainerId);
  QJsonArray containers;
  for (const auto &id : containerIds) {
    if (containers.size() >= MaxContainers) {
      truncated = true;
      break;
    }
    const auto row = rows.value(id);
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
      QStringList pageIds, kept;
      leaves(page.root(), pageIds);
      for (const auto &leaf : pageIds)
        if (listed.contains(leaf))
          kept.append(leaf);
      if (kept.size() > MaxWindowIds) {
        kept = kept.mid(0, MaxWindowIds);
        truncated = true;
      }
      QJsonArray windowIds;
      for (const auto &leaf : kept)
        windowIds.append(clean(leaf, truncated));
      // AGENT-CONTRACT: an unrenamed tab's name is a stable identity label
      // ("Tab 3"), not its position; clients address tabs by `index`.
      tabs.append(QJsonObject{
          {QStringLiteral("index"), int(index)},
          {QStringLiteral("name"), clean(page.displayName(), truncated)},
          {QStringLiteral("renamed"), !page.name().isEmpty()},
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
  // Hard byte ceiling. Serialize once, then subtract each shed element's own
  // serialized size (plus its comma); trailing containers go first.
  const auto size = [](const QJsonObject &o) {
    return QJsonDocument(o).toJson(QJsonDocument::Compact).size() + 1;
  };
  qsizetype total = size({{QStringLiteral("activeWindowId"), activeWindowId},
                          {QStringLiteral("activeContainerId"), activeContainerId},
                          {QStringLiteral("windows"), windows},
                          {QStringLiteral("containers"), containers},
                          {QStringLiteral("truncated"), true}}) + 64;
  while (total > MaxBytes && (!containers.isEmpty() || !windows.isEmpty())) {
    auto &array = containers.isEmpty() ? windows : containers;
    total -= size(array.last().toObject());
    array.removeLast();
    truncated = true;
  }
  return QJsonObject{
      {QStringLiteral("activeWindowId"), clean(activeWindowId, truncated)},
      {QStringLiteral("activeContainerId"),
       clean(activeContainerId, truncated)},
      {QStringLiteral("windows"), windows},
      {QStringLiteral("containers"), containers},
      {QStringLiteral("truncated"), truncated}};
}
} // namespace QindaQt::Compositor::KWinIntegration
