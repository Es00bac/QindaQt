// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Shared fixture for the roster presentation tests (ADR-0455): a QML fake of
// the controller facade, row/container builders, item lookups, and the Rig
// that hosts a roster in an offscreen window under a published theme. The
// geometry/states suite and the input suite both include it; neither
// redefines any of this.

#include "task_list_applet_qml_theme_fixture.h"

#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QtTest>

#include <memory>

namespace RosterTest {

inline constexpr auto kFacade = R"qml(
import QtQuick
QtObject {
    property string phaseText: "ready"
    property var entryRows: []
    property var windowRows: []
    property double generationRevision: 7
    property int totalEntryCount: entryRows.length
    property int overflowCount: 0
    property bool feedbackPresent: false
    property string feedback: ""
    property bool canActivate: true
    property bool canManage: true
    property bool previewsEnabled: false
    property var calls: []
    function rec(name, args) { calls = calls.concat([name + ":" + args.join(",")]); return true }
    function activateTask(t, r) { return rec("activateTask", [t, r]) }
    function activateTaskWindow(t, w, r) { return rec("activateTaskWindow", [t, w, r]) }
    function minimizeTask(t, r) { return rec("minimizeTask", [t, r]) }
    function closeTask(t, r) { return rec("closeTask", [t, r]) }
    function closeTaskWindow(t, w, r) { return rec("closeTaskWindow", [t, w, r]) }
    function raiseTask(t, r) { return rec("raiseTask", [t, r]) }
    function ungroupContainer(t, r) { return rec("ungroupContainer", [t, r]) }
    function clearFeedback() { feedbackPresent = false }
}
)qml";

inline QVariantMap windowRow(const QString &id, const QString &title,
                      const QVariantMap &extra = {}) {
  QVariantMap row{{QStringLiteral("taskId"), id},
                  {QStringLiteral("kind"), QStringLiteral("window")},
                  {QStringLiteral("title"), title},
                  {QStringLiteral("applicationId"), QStringLiteral("app.") + id},
                  {QStringLiteral("applicationName"), title},
                  {QStringLiteral("iconText"), title.left(1)},
                  {QStringLiteral("iconName"), QString()},
                  {QStringLiteral("iconResolved"), false},
                  {QStringLiteral("colorHex"), QString()},
                  {QStringLiteral("windowCount"), 1},
                  {QStringLiteral("active"), false},
                  {QStringLiteral("minimized"), false},
                  {QStringLiteral("iconified"), false},
                  {QStringLiteral("urgent"), false},
                  {QStringLiteral("pending"), false},
                  {QStringLiteral("accessibleName"), title},
                  {QStringLiteral("generationRevision"), 7},
                  {QStringLiteral("memberWindowIds"), QStringList{}},
                  {QStringLiteral("windowId"), QString()}};
  row.insert(extra);
  return row;
}

// A container entry plus its member rows (the controller's windowRows shape:
// one row per member, `windowId` set, `active` only for the visible primary).
struct Container {
  QVariantMap entry;
  QVariantList members;
};

inline Container container(const QString &id, int count, const QString &color,
                    bool active, int activeMember = 0) {
  Container out;
  QStringList ids;
  for (int i = 0; i < count; ++i) {
    const QString windowId = id + QStringLiteral("-m%1").arg(i + 1);
    ids << windowId;
    out.members << windowRow(
        id, QStringLiteral("Member %1").arg(i + 1),
        {{QStringLiteral("windowId"), windowId},
         {QStringLiteral("memberWindowIds"), QStringList{windowId}},
         {QStringLiteral("active"), active && i == activeMember}});
  }
  out.entry = windowRow(
      id, QStringLiteral("Group %1").arg(id),
      {{QStringLiteral("kind"), QStringLiteral("container")},
       {QStringLiteral("windowCount"), count},
       {QStringLiteral("colorHex"), color},
       {QStringLiteral("active"), active},
       {QStringLiteral("iconName"), QStringLiteral("qindaqt-container-symbolic")},
       {QStringLiteral("accessibleName"),
        QStringLiteral("Group %1, %2 windows").arg(id).arg(count)},
       {QStringLiteral("memberWindowIds"), ids}});
  return out;
}

inline QList<QQuickItem *> itemsNamed(QQuickItem *root, const QString &name) {
  QList<QQuickItem *> matches;
  if (root->objectName() == name)
    matches.append(root);
  for (QQuickItem *child : root->childItems())
    matches.append(itemsNamed(child, name));
  return matches;
}

inline QQuickItem *plateFor(QQuickItem *root, const QString &taskId) {
  for (QQuickItem *plate :
       itemsNamed(root, QStringLiteral("taskListRosterPlate"))) {
    if (plate->property("entry").toMap().value(QStringLiteral("taskId")).toString()
        == taskId)
      return plate;
  }
  return nullptr;
}

inline QQuickItem *child(QQuickItem *plate, const QString &name) {
  const auto found = itemsNamed(plate, name);
  return found.isEmpty() ? nullptr : found.first();
}

inline QPointF centerIn(QQuickItem *item, QQuickItem *ancestor) {
  return item->mapToItem(ancestor, QPointF(item->width() / 2, item->height() / 2));
}

// One engine + published theme + fake facade + roster, in a window.
struct Rig {
  QQmlEngine engine;
  std::unique_ptr<QObject> facade;
  std::unique_ptr<QObject> rosterOwner;
  std::unique_ptr<QQuickWindow> window;
  QQuickItem *roster = nullptr;
  QString error;

  bool publishTheme(const QString &themeFile) {
    engine.addImportPath(QStringLiteral(QINDAQT_TASK_LIST_APPLET_QML_IMPORT_PATH));
    QQmlComponent registration(&engine);
    registration.setData(R"qml(
        import QtQuick
        import QindaQt.Tokens 1.0
        QtObject { property int revision: Tokens.qstRevision }
    )qml", QUrl(QStringLiteral("inline:token-registration.qml")));
    for (int spin = 0; spin < 100 && registration.isLoading(); ++spin)
      QTest::qWait(10);
    if (!registration.isReady()) {
      error = registration.errorString();
      return false;
    }
    std::unique_ptr<QObject> keep(registration.create());
    if (keep == nullptr) {
      error = registration.errorString();
      return false;
    }
    auto *tokens = engine.singletonInstance<QindaQt::DesignTokens::TokenFacade *>(
        "QindaQt.Tokens", "Tokens");
    const auto loaded = QindaQt::Themes::ThemeLoader::fromFile(
        QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes/") + themeFile);
    if (!loaded.ok) {
      error = loaded.error;
      return false;
    }
    return tokens != nullptr && tokens->publish(loaded.theme, {}, &error);
  }

  bool start(const QSize &size, bool vertical, const QString &theme,
             const QVariantList &entries, const QVariantList &windows) {
    if (!publishTheme(theme))
      return false;
    QQmlComponent facadeComponent(&engine);
    facadeComponent.setData(kFacade, QUrl(QStringLiteral("inline:facade.qml")));
    for (int spin = 0; spin < 100 && facadeComponent.isLoading(); ++spin)
      QTest::qWait(10);
    facade.reset(facadeComponent.create());
    if (facade == nullptr) {
      error = facadeComponent.errorString() + QStringLiteral(" (facade)");
      return false;
    }
    facade->setProperty("windowRows", windows);
    facade->setProperty("entryRows", entries);
    QQmlComponent component(&engine);
    component.loadFromModule(QStringLiteral("QindaQt.Shell.TaskList"),
                             QStringLiteral("TaskListRoster"));
    for (int spin = 0; spin < 200 && component.isLoading(); ++spin)
      QTest::qWait(10);
    if (!component.isReady()) {
      error = component.errorString();
      return false;
    }
    rosterOwner.reset(component.createWithInitialProperties(
        {{QStringLiteral("access"), QVariant::fromValue(facade.get())},
         {QStringLiteral("vertical"), vertical}}));
    roster = qobject_cast<QQuickItem *>(rosterOwner.get());
    if (roster == nullptr) {
      error = component.errorString();
      return false;
    }
    window = std::make_unique<QQuickWindow>();
    window->resize(size);
    roster->setParentItem(window->contentItem());
    roster->setSize(size);
    window->show();
    return QTest::qWaitForWindowExposed(window.get());
  }

  QStringList calls() const { return facade->property("calls").toStringList(); }
  void clearCalls() { facade->setProperty("calls", QVariantList{}); }
};


struct Entries {
  QVariantList rows;
  QVariantList windows;
};

// The brief's review column, top to bottom.
inline Entries reviewColumn() {
  Entries e;
  e.rows << windowRow(QStringLiteral("a"), QStringLiteral("Terminal"),
                      {{QStringLiteral("active"), true}});
  e.rows << windowRow(QStringLiteral("b"), QStringLiteral("Browser"));
  e.rows << windowRow(QStringLiteral("c"), QStringLiteral("Files"));
  const Container three = container(QStringLiteral("g3"), 3, QStringLiteral("#63C7BA"), false);
  e.rows << three.entry;
  e.windows += three.members;
  const Container six = container(QStringLiteral("g6"), 6, QStringLiteral("#E8834A"), true, 2);
  e.rows << six.entry;
  e.windows += six.members;
  const Container nine = container(QStringLiteral("g9"), 9, QStringLiteral("#9FF0C8"), false);
  e.rows << nine.entry;
  e.windows += nine.members;
  e.rows << windowRow(QStringLiteral("min"), QStringLiteral("Minimized"),
                      {{QStringLiteral("minimized"), true}});
  e.rows << windowRow(QStringLiteral("roll"), QStringLiteral("Rolled up"),
                      {{QStringLiteral("iconified"), true}});
  e.rows << windowRow(QStringLiteral("urg"), QStringLiteral("Urgent"),
                      {{QStringLiteral("urgent"), true}});
  return e;
}


}  // namespace RosterTest
