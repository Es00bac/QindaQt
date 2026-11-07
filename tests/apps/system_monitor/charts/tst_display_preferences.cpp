// SPDX-License-Identifier: GPL-3.0-or-later
#include "display_preferences.h"

#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

using namespace QindaQt::SystemMonitor;

class DisplayPreferencesTest : public QObject {
  Q_OBJECT
private Q_SLOTS:
  void defaultsAreSensiblePerScope() {
    QTemporaryDir dir;
    QSettings settings(dir.filePath("s.ini"), QSettings::IniFormat);
    DisplayPreferences prefs(&settings);
    const QVariantMap cpu = prefs.options("cpu.trace");
    QCOMPARE(cpu.value("style").toString(), QString("area"));
    QCOMPARE(cpu.value("window").toInt(), 60);
    QCOMPARE(cpu.value("scale").toString(), QString("fixed"));
    QVERIFY(cpu.value("grid").toBool());
    QVERIFY(cpu.value("legend").toBool());
    QVERIFY(!cpu.value("smooth").toBool());
    QCOMPARE(prefs.value("network.trace", "style").toString(), QString("mirrored"));
    QCOMPARE(prefs.value("network.trace", "scale").toString(), QString("auto"));
    QCOMPARE(prefs.value("cpu.cores", "coreView").toString(), QString("bars"));
    QCOMPARE(prefs.value("global", "unit").toString(), QString("C"));
    QCOMPARE(prefs.value("sensor:pci:1/temp1_input", "display").toString(), QString("readout"));
    QVERIFY(prefs.value("sensor:pci:1/temp1_input", "visible").toBool());
    QVERIFY(!prefs.options("sensor:x").contains("warn")); // unset means "use sampler's"
    QVERIFY(prefs.options("nope.scope").isEmpty());
    QVERIFY(!prefs.hasOverrides());
  }
  void rejectsInvalidValuesAndKeys() {
    QTemporaryDir dir;
    QSettings settings(dir.filePath("s.ini"), QSettings::IniFormat);
    DisplayPreferences prefs(&settings);
    QVERIFY(!prefs.setValue("cpu.trace", "style", "radar"));
    QVERIFY(!prefs.setValue("cpu.trace", "window", 45));
    QVERIFY(!prefs.setValue("cpu.trace", "grid", "yes"));
    QVERIFY(!prefs.setValue("cpu.trace", "bogus", 1));
    QVERIFY(!prefs.setValue("unknown", "style", "line"));
    QVERIFY(!prefs.setValue("sensor:a", "warn", "hot"));
    QVERIFY(!prefs.setValue("cpu.total", "display", "trend")); // sensor-only choice
    QCOMPARE(prefs.revision(), 0);
    QVERIFY(!prefs.hasOverrides());
  }
  void roundTripsThroughSettings() {
    QTemporaryDir dir;
    const QString file = dir.filePath("s.ini");
    {
      QSettings settings(file, QSettings::IniFormat);
      DisplayPreferences prefs(&settings);
      QVERIFY(prefs.setValue("memory.trace", "style", "stacked"));
      QVERIFY(prefs.setValue("memory.trace", "window", 900));
      QVERIFY(prefs.setValue("memory.trace", "grid", false));
      QVERIFY(prefs.setValue("cpu.cores", "coreView", "heatmap"));
      QVERIFY(prefs.setValue("global", "unit", "F"));
      QVERIFY(prefs.setValue("sensor:a/temp1", "visible", false));
      QVERIFY(prefs.setValue("sensor:a/temp1", "warn", 70.5));
      QVERIFY(prefs.setValue("cpu.total", "display", "gauge"));
    }
    QSettings settings(file, QSettings::IniFormat);
    DisplayPreferences prefs(&settings);
    QCOMPARE(prefs.value("memory.trace", "style").toString(), QString("stacked"));
    QCOMPARE(prefs.value("memory.trace", "window").toInt(), 900);
    QVERIFY(!prefs.value("memory.trace", "grid").toBool());
    QVERIFY(prefs.value("memory.trace", "legend").toBool()); // untouched default
    QCOMPARE(prefs.value("cpu.cores", "coreView").toString(), QString("heatmap"));
    QCOMPARE(prefs.value("global", "unit").toString(), QString("F"));
    QVERIFY(!prefs.value("sensor:a/temp1", "visible").toBool());
    QCOMPARE(prefs.value("sensor:a/temp1", "warn").toDouble(), 70.5);
    QCOMPARE(prefs.value("cpu.total", "display").toString(), QString("gauge"));
  }
  void settingDefaultStoresNothingAndClearRemovesThreshold() {
    QTemporaryDir dir;
    QSettings settings(dir.filePath("s.ini"), QSettings::IniFormat);
    DisplayPreferences prefs(&settings);
    QVERIFY(prefs.setValue("cpu.trace", "style", "line"));
    QVERIFY(prefs.hasOverrides());
    QVERIFY(prefs.setValue("cpu.trace", "style", "area")); // back to default
    QVERIFY(!prefs.hasOverrides());
    QVERIFY(prefs.setValue("sensor:a", "crit", 90.0));
    prefs.clearValue("sensor:a", "crit");
    QVERIFY(!prefs.options("sensor:a").contains("crit"));
  }
  void resetScopeOnlyTouchesThatScope() {
    DisplayPreferences prefs;
    QTemporaryDir dir;
    QSettings settings(dir.filePath("s.ini"), QSettings::IniFormat);
    DisplayPreferences scoped(&settings);
    QVERIFY(scoped.setValue("cpu.trace", "style", "line"));
    QVERIFY(scoped.setValue("memory.trace", "style", "line"));
    scoped.resetScope("cpu.trace");
    QCOMPARE(scoped.value("cpu.trace", "style").toString(), QString("area"));
    QCOMPARE(scoped.value("memory.trace", "style").toString(), QString("line"));
  }
  void resetClearsMemoryAndStorage() {
    QTemporaryDir dir;
    const QString file = dir.filePath("s.ini");
    QSettings settings(file, QSettings::IniFormat);
    DisplayPreferences prefs(&settings);
    QSignalSpy spy(&prefs, &DisplayPreferences::changed);
    QVERIFY(prefs.setValue("cpu.trace", "smooth", true));
    prefs.reset();
    QCOMPARE(spy.count(), 2);
    QVERIFY(!prefs.value("cpu.trace", "smooth").toBool());
    DisplayPreferences reloaded(&settings);
    QVERIFY(!reloaded.hasOverrides());
  }
  void corruptStoredDataFallsBackToDefaults() {
    QTemporaryDir dir;
    QSettings settings(dir.filePath("s.ini"), QSettings::IniFormat);
    settings.setValue("qindaqt/system-monitor/display/prefs",
                      R"({"version":1,"scopes":{"cpu.trace":{"style":"radar","window":300,"zzz":1},
                          "bogus":{"style":"line"},"sensor:a":{"warn":"hot","crit":88}}})");
    DisplayPreferences prefs(&settings);
    QCOMPARE(prefs.value("cpu.trace", "style").toString(), QString("area")); // invalid dropped
    QCOMPARE(prefs.value("cpu.trace", "window").toInt(), 300);               // valid kept
    QCOMPARE(prefs.value("sensor:a", "crit").toDouble(), 88.0);
    QVERIFY(!prefs.options("sensor:a").contains("warn"));
    settings.setValue("qindaqt/system-monitor/display/prefs", "not json");
    DisplayPreferences broken(&settings);
    QVERIFY(!broken.hasOverrides());
  }
  void choicesListWhatTheMenuMayOffer() {
    DisplayPreferences prefs;
    QCOMPARE(prefs.choices("cpu.trace", "window"), (QVariantList{30, 60, 300, 900}));
    QVERIFY(prefs.choices("cpu.trace", "style").contains("stacked"));
    QVERIFY(prefs.choices("sensor:a", "display").contains("trend"));
    QVERIFY(!prefs.choices("cpu.total", "display").contains("trend"));
    QVERIFY(prefs.choices("cpu.trace", "warn").isEmpty());
  }
};

QTEST_GUILESS_MAIN(DisplayPreferencesTest)
#include "tst_display_preferences.moc"
