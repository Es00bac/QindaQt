// SPDX-License-Identifier: GPL-3.0-or-later
#include "display_preferences.h"
#include "sensor_catalog.h"

#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

#include <cmath>

using namespace QindaQt::SystemMonitor;

namespace {
QVariantMap sensor(const QString &id, const QString &chip, const QString &group,
                   const QString &kind, double value, const QString &unit,
                   QVariant max = {}, QVariant crit = {}) {
  QVariantMap s{{"id", id}, {"name", id}, {"chip", chip}, {"group", group},
                {"kind", kind}, {"value", value}, {"unit", unit}};
  if (max.isValid()) {
    s.insert("max", max);
  }
  if (crit.isValid()) {
    s.insert("crit", crit);
  }
  return s;
}
} // namespace

class SensorCatalogTest : public QObject {
  Q_OBJECT
private Q_SLOTS:
  void groupsByChipAndDisambiguatesDuplicateNames() {
    const QVariantList sensors{
        sensor("pci:1/fan1_input", "nct6798", "pci:1", "fan", 900, "RPM"),
        sensor("pci:1/temp2_input", "nct6798", "pci:1", "temperature", 40, "C"),
        sensor("pci:1/temp1_input", "nct6798", "pci:1", "temperature", 41, "C"),
        sensor("pci:0000:03:00.0/temp1_input", "nvme", "pci:0000:03:00.0", "temperature", 30, "C"),
        sensor("pci:0000:04:00.0/temp1_input", "nvme", "pci:0000:04:00.0", "temperature", 31, "C"),
        sensor("chip:acpitz/temp1_input", "acpitz", "chip:acpitz", "temperature", 50, "C"),
    };
    const QVariantList groups = SensorCatalog::groups(sensors);
    QCOMPARE(groups.size(), 4);
    QCOMPARE(groups[0].toMap()["title"].toString(), QString("acpitz"));
    QCOMPARE(groups[1].toMap()["title"].toString(), QString("nct6798"));
    QCOMPARE(groups[2].toMap()["title"].toString(), QString("nvme (0000:03:00.0)"));
    QCOMPARE(groups[3].toMap()["title"].toString(), QString("nvme (0000:04:00.0)"));
    const QVariantList nct = groups[1].toMap()["sensors"].toList();
    QCOMPARE(nct.size(), 3);
    // Temperatures before fans, then by id.
    QCOMPARE(nct[0].toMap()["id"].toString(), QString("pci:1/temp1_input"));
    QCOMPARE(nct[2].toMap()["id"].toString(), QString("pci:1/fan1_input"));
  }
  void defaultThresholdsComeFromHwmonLimitsOnlyWhenPresent() {
    auto t = SensorCatalog::defaultThresholds(
        sensor("a", "c", "g", "temperature", 40, "C", 80.0, 95.0));
    QCOMPARE(*t.warn, 80.0);
    QCOMPARE(*t.crit, 95.0);
    t = SensorCatalog::defaultThresholds(sensor("a", "c", "g", "temperature", 40, "C"));
    QVERIFY(!t.warn.has_value());
    QVERIFY(!t.crit.has_value());
    t = SensorCatalog::defaultThresholds(
        sensor("a", "c", "g", "temperature", 40, "C", QVariant(), 100.0));
    QVERIFY(!t.warn.has_value());
    QCOMPARE(*t.crit, 100.0);
  }
  void levelFollowsThresholds() {
    QCOMPARE(SensorCatalog::level(50, 70, 90), 0);
    QCOMPARE(SensorCatalog::level(70, 70, 90), 1);
    QCOMPARE(SensorCatalog::level(95, 70, 90), 2);
    QCOMPARE(SensorCatalog::level(95, QVariant(), QVariant()), 0);
    QCOMPARE(SensorCatalog::level(95, 70, QVariant()), 1);
    QCOMPARE(SensorCatalog::level(std::nan(""), 70, 90), 0);
  }
  void unitConversionOnlyTouchesTemperatures() {
    QCOMPARE(SensorCatalog::displayValue(100.0, "C", "F"), 212.0);
    QCOMPARE(SensorCatalog::displayValue(0.0, "C", "F"), 32.0);
    QCOMPARE(SensorCatalog::displayValue(100.0, "C", "C"), 100.0);
    QCOMPARE(SensorCatalog::displayValue(1200.0, "RPM", "F"), 1200.0);
    QCOMPARE(SensorCatalog::displayUnit("C", "F"), QString("°F"));
    QCOMPARE(SensorCatalog::displayUnit("W", "F"), QString("W"));
  }
  void describeMergesPreferencesDefaultsAndUnit() {
    QTemporaryDir dir;
    QSettings settings(dir.filePath("s.ini"), QSettings::IniFormat);
    DisplayPreferences prefs(&settings);
    SensorCatalog catalog(&prefs);
    const QVariantMap s = sensor("a/temp1", "cpu", "g", "temperature", 85.0, "C", 80.0, 95.0);

    QVariantMap d = catalog.describe(s);
    QCOMPARE(d["level"].toInt(), 1); // above sampler max, below crit
    QCOMPARE(d["text"].toString(), QString("85.0 °C"));
    QVERIFY(d["visible"].toBool());
    QCOMPARE(d["warn"].toDouble(), 80.0);

    // A user threshold replaces the default for that side only.
    QVERIFY(prefs.setValue("sensor:a/temp1", "warn", 90.0));
    QVERIFY(prefs.setValue("sensor:a/temp1", "crit", 84.0));
    d = catalog.describe(s);
    QCOMPARE(d["level"].toInt(), 2);
    QVERIFY(!catalog.thresholdsFor(s)["warnIsDefault"].toBool());

    QVERIFY(prefs.setValue("global", "unit", "F"));
    QVERIFY(prefs.setValue("sensor:a/temp1", "display", "trend"));
    d = catalog.describe(s);
    QCOMPARE(d["text"].toString(), QString("185.0 °F"));
    QCOMPARE(d["display"].toString(), QString("trend"));
    QCOMPARE(d["level"].toInt(), 2); // thresholds stay in degC, unaffected by unit
  }
  void unavailableSensorDescribesAsDash() {
    DisplayPreferences prefs;
    SensorCatalog catalog(&prefs);
    QVariantMap s = sensor("a", "c", "g", "fan", 0, "RPM");
    s["value"] = QVariant();
    const QVariantMap d = catalog.describe(s);
    QCOMPARE(d["text"].toString(), QString("—"));
    QCOMPARE(d["level"].toInt(), 0);
  }
};

QTEST_GUILESS_MAIN(SensorCatalogTest)
#include "tst_sensor_catalog.moc"
