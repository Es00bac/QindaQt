// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Shared fixture for the dashboard layout and chart rendering tests: loads
// the real Dashboard.qml from the source tree against deterministic fake
// telemetry, so a failure names a layout or drawing defect, not the machine
// the test happens to run on.

#include "chart_registration.h"
#include "display_preferences.h"
#include "history_store.h"
#include "monitor_facade.h"
#include "process_table_model.h"
#include "sensor_catalog.h"

#include <QDateTime>
#include <QObject>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

namespace QindaQt::SystemMonitor::Testing {

// Stands in for MonitorEngine: the QML only reads these members.
class FakeMonitor final : public QObject {
  Q_OBJECT
  Q_PROPERTY(QVariantMap snapshot MEMBER snapshot NOTIFY updated)
  Q_PROPERTY(bool paused MEMBER paused NOTIFY updated)
  Q_PROPERTY(int interval MEMBER interval NOTIFY updated)

public:
  QVariantMap snapshot;
  bool paused = false;
  int interval = 1000;
  Q_INVOKABLE void requestSample() {}
  Q_INVOKABLE QString processAction(qint64, quint64, const QString &, int = 0) {
    return {};
  }
Q_SIGNALS:
  void updated();
};

inline QVariantMap fakeSnapshot(int step, int coreCount, qint64 baseMs) {
  QVariantList cores;
  for (int i = 0; i < coreCount; ++i) {
    cores.append(QVariantMap{{"id", i}, {"usage", double((step * 7 + i * 13) % 100)}});
  }
  const double total = 32.0 * 1024 * 1024 * 1024;
  return {{"timestamp", baseMs + qint64(step) * 1000},
          {"cpu", double((step * 5) % 100)},
          {"cores", cores},
          {"memory", QVariantMap{{"total", total}, {"used", total * (0.4 + 0.1 * (step % 5) / 5)},
                                 {"cached", total * 0.15}, {"available", total * 0.5},
                                 {"swapTotal", 8.0 * 1024 * 1024 * 1024},
                                 {"swapUsed", 1.0 * 1024 * 1024 * 1024}}},
          {"disks", QVariantList{QVariantMap{{"id", "8:0"}, {"name", "nvme0n1"},
                                             {"readRate", double(step * 40000 % 9000000)},
                                             {"writeRate", double(step * 70000 % 5000000)},
                                             {"busy", double(step % 100)}},
                                 QVariantMap{{"id", "8:16"}, {"name", "sda"}, {"readRate", 1000.0},
                                             {"writeRate", 2000.0}, {"busy", 3.0}}}},
          {"filesystems", QVariantList{QVariantMap{{"path", "/"}, {"device", "/dev/nvme0n1p2"},
                                                   {"total", 500e9}, {"used", 200e9}, {"available", 300e9}},
                                       QVariantMap{{"path", "/home/someone/very/long/mount/point"},
                                                   {"device", "/dev/sda1"}, {"total", 2e12},
                                                   {"used", 1.9e12}, {"available", 0.1e12}}}},
          {"network", QVariantList{QVariantMap{{"name", "eth0"}, {"rxRate", double(step * 30000 % 8000000)},
                                               {"txRate", double(step * 9000 % 900000)},
                                               {"rxBytes", 5e9}, {"txBytes", 2e9}}}},
          {"uptime", 86400.0}, {"load1", 1.5}, {"load5", 1.2}, {"load15", 1.0}};
}

inline QVariantMap fakeHardware() {
  QVariantList sensors;
  const auto add = [&sensors](const QString &id, const QString &name, const QString &chip,
                              const QString &group, const QString &kind, double value,
                              const QString &unit, QVariant max = {}, QVariant crit = {}) {
    QVariantMap s{{"id", id}, {"name", name}, {"chip", chip}, {"group", group},
                  {"kind", kind}, {"value", value}, {"unit", unit}};
    if (max.isValid()) {
      s["max"] = max;
    }
    if (crit.isValid()) {
      s["crit"] = crit;
    }
    sensors.append(s);
  };
  for (int i = 1; i <= 6; ++i) {
    add(QString("pci:0000:00:18.3/temp%1_input").arg(i), QString("Core %1").arg(i), "k10temp",
        "pci:0000:00:18.3", "temperature", 45.0 + i * 5, "C", 80.0, 95.0);
  }
  add("pci:0000:03:00.0/temp1_input", "Composite", "nvme", "pci:0000:03:00.0", "temperature", 97.0,
      "C", 80.0, 95.0); // above crit
  add("pci:0000:04:00.0/temp1_input", "Composite", "nvme", "pci:0000:04:00.0", "temperature", 85.0,
      "C", 80.0, 95.0); // between warn and crit
  add("chip:nct/fan1_input", "CPU fan with a rather long descriptive label", "nct6798",
      "chip:nct", "fan", 1450.0, "RPM");
  add("chip:nct/in0_input", "Vcore", "nct6798", "chip:nct", "voltage", 1.12, "V");
  add("chip:nct/power1_input", "Package", "nct6798", "chip:nct", "power", 65.5, "W");
  QVariantList gpus{QVariantMap{{"id", "pci:0000:01:00.0"}, {"name", "Test GPU"},
                                {"driver", "amdgpu"}, {"busy", 61}, {"memoryUsed", 3e9},
                                {"memoryTotal", 8e9}, {"temperature", 66.0}, {"power", 120.5}}};
  return {{"sensors", sensors}, {"gpus", gpus}, {"cpuModel", "Test CPU"}, {"frequencyMHz", 3600.0}};
}

// One process-wide environment: QML singleton instances are registered once
// and cannot be replaced, so every test row shares them and reloads only the
// view.
class Environment final {
public:
  Environment() {
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_settings.path());
    registerChartTypes();
    const qint64 base = QDateTime::currentMSecsSinceEpoch() - 700 * 1000;
    const QVariantMap hardware = fakeHardware();
    for (int step = 0; step < 700; ++step) {
      history.ingestSnapshot(fakeSnapshot(step, 32, base));
      if (step % 2 == 0) {
        history.ingestHardware(hardware, base + qint64(step) * 1000);
      }
    }
    monitor.snapshot = fakeSnapshot(699, 32, base);
    // The real facade samples once at construction; wait for that to land,
    // then replace it with the fixed sensor set and stop further sampling.
    facade.setPaused(true);
    for (int i = 0; i < 150 && !facade.hardwareAvailable(); ++i) {
      QTest::qWait(20);
    }
    QTest::qWait(50);
    facade.injectHardware(hardware);
    qmlRegisterSingletonInstance("QindaQt.SystemMonitor", 1, 0, "History", &history);
    qmlRegisterSingletonInstance("QindaQt.SystemMonitor", 1, 0, "Prefs", &prefs);
    qmlRegisterSingletonInstance("QindaQt.SystemMonitor", 1, 0, "Sensors", &sensors);
    qmlRegisterSingletonInstance("QindaQt.SystemMonitor", 1, 0, "Monitor", &monitor);
    qmlRegisterSingletonInstance("QindaQt.SystemMonitor", 1, 0, "Facade", &facade);
    qmlRegisterSingletonInstance("QindaQt.SystemMonitor", 1, 0, "Processes", &processes);
  }

  QTemporaryDir m_settings;
  // AGENT-GUARD: ONE engine for every view. A singleton registered with
  // qmlRegisterSingletonInstance may only be touched by a single engine, so a
  // second QQuickView with its own engine gets null singletons.
  QQmlEngine engine;
  HistoryStore history;
  DisplayPreferences prefs;
  SensorCatalog sensors{&prefs};
  FakeMonitor monitor;
  MonitorFacade facade;
  ProcessTableModel processes;
};

/// Every item below `root` by VISUAL parentage. QObject::findChildren misses
/// Repeater delegates (their QObject parent is not the visual one), which
/// is exactly where the sensor cards and GPU cards live.
inline QList<QQuickItem *> allItems(QQuickItem *root) {
  QList<QQuickItem *> out;
  QList<QQuickItem *> stack{root};
  while (!stack.isEmpty()) {
    QQuickItem *item = stack.takeLast();
    for (QQuickItem *child : item->childItems()) {
      out.append(child);
      stack.append(child);
    }
  }
  return out;
}

inline QQuickItem *child(QQuickItem *root, const char *objectName) {
  for (QQuickItem *item : allItems(root)) {
    if (item->objectName() == QLatin1String(objectName)) {
      return item;
    }
  }
  return nullptr;
}

/// Warnings raised while QML loads or runs; tests assert it stays empty.
inline QStringList &qmlWarnings() {
  static QStringList list;
  return list;
}

inline void collectWarnings(QtMsgType type, const QMessageLogContext &, const QString &message) {
  if (type == QtWarningMsg || type == QtCriticalMsg || type == QtFatalMsg) {
    qmlWarnings().append(message);
  }
}

inline std::unique_ptr<QQuickView> loadDashboard(Environment &env, QSize logicalSize,
                                                  QString *error) {
  // The dock persists its arrangement; without this the second size would
  // restore the first size's extents and the responsive defaults go untested.
  {
    QSettings settings;
    settings.remove(QStringLiteral("qindaqt/system-monitor/layout"));
    settings.sync();
  }
  auto view = std::make_unique<QQuickView>(&env.engine, nullptr);
  view->setResizeMode(QQuickView::SizeRootObjectToView);
  view->setSource(QUrl::fromLocalFile(QStringLiteral(SYSTEM_MONITOR_QML_DIR "/Dashboard.qml")));
  if (view->status() != QQuickView::Ready) {
    *error = QStringLiteral("Dashboard.qml did not load");
    for (const auto &e : view->errors()) {
      error->append(QLatin1Char('\n') + e.toString());
    }
    return nullptr;
  }
  view->resize(logicalSize);
  view->show();
  if (!QTest::qWaitForWindowExposed(view.get())) {
    *error = QStringLiteral("window never exposed");
    return nullptr;
  }
  QTest::qWait(500); // the dashboard re-fits its default panel sizes ~120 ms after a resize
  return view;
}

} // namespace QindaQt::SystemMonitor::Testing
