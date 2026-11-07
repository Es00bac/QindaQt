// SPDX-License-Identifier: GPL-3.0-or-later
#include "history_store.h"
#include "ring_series.h"

#include <QtTest>

#include <cmath>

using namespace QindaQt::SystemMonitor;

class RingSeriesTest : public QObject {
  Q_OBJECT
private Q_SLOTS:
  void wraparoundKeepsNewestInOrder() {
    RingSeries s(4);
    for (int i = 1; i <= 10; ++i) {
      QVERIFY(s.push(i * 1000, i));
    }
    QCOMPARE(s.size(), 4);
    QCOMPARE(s.valueAt(0), 7.0);
    QCOMPARE(s.valueAt(3), 10.0);
    QCOMPARE(s.timestampAt(0), qint64(7000));
    QCOMPARE(s.last(), 10.0);
  }
  void rejectsNonIncreasingTimestamps() {
    RingSeries s(8);
    QVERIFY(s.push(1000, 1));
    QVERIFY(!s.push(1000, 2));
    QVERIFY(!s.push(900, 3));
    QCOMPARE(s.size(), 1);
    QCOMPARE(s.last(), 1.0);
  }
  void windowSelectsOnlyTrailingSamples_data() {
    QTest::addColumn<int>("windowSeconds");
    QTest::addColumn<int>("expectedKnown");
    // One sample per second for 1000 s; a window of N seconds holds N samples.
    QTest::newRow("30s") << 30 << 30;
    QTest::newRow("1m") << 60 << 60;
    QTest::newRow("5m") << 300 << 300;
    QTest::newRow("15m") << 900 << 900;
  }
  void windowSelectsOnlyTrailingSamples() {
    QFETCH(int, windowSeconds);
    QFETCH(int, expectedKnown);
    RingSeries s(2048);
    for (int i = 1; i <= 1000; ++i) {
      s.push(i * 1000, i);
    }
    // Columns == seconds so every bucket holds exactly one sample.
    const QVector<double> out =
        s.resample(1000 * 1000, qint64(windowSeconds) * 1000, windowSeconds,
                   RingSeries::Aggregate::Mean);
    QCOMPARE(out.size(), windowSeconds);
    int known = 0;
    for (double v : out) {
      known += std::isnan(v) ? 0 : 1;
    }
    QCOMPARE(known, expectedKnown);
    QCOMPARE(out.last(), 1000.0);
    QCOMPARE(out.first(), double(1000 - windowSeconds + 1));
  }
  void downsamplingMeanAndMax() {
    RingSeries s(64);
    for (int i = 1; i <= 8; ++i) {
      s.push(i * 1000, i == 3 ? 100.0 : 1.0);
    }
    const auto mean = s.resample(8000, 8000, 2, RingSeries::Aggregate::Mean);
    const auto peak = s.resample(8000, 8000, 2, RingSeries::Aggregate::Max);
    QCOMPARE(mean.size(), 2);
    QCOMPARE(mean[0], (1 + 1 + 100 + 1) / 4.0);
    QCOMPARE(mean[1], 1.0);
    // A spike must survive downsampling when peaks are asked for.
    QCOMPARE(peak[0], 100.0);
  }
  void gapsStayGapsAndHoldCarriesSlowSeries() {
    RingSeries s(16);
    s.push(2000, 5.0);
    s.push(4000, std::nan(""));
    const auto noHold = s.resample(8000, 8000, 8, RingSeries::Aggregate::Mean);
    QVERIFY(std::isnan(noHold[0]));
    QCOMPARE(noHold[1], 5.0);
    QVERIFY(std::isnan(noHold[3])); // the NaN sample is a gap, not zero
    const auto held = s.resample(8000, 8000, 8, RingSeries::Aggregate::Mean, 2500);
    QCOMPARE(held[2], 5.0);
  }
  void emptySeriesAndBadArgumentsGiveGaps() {
    RingSeries s(4);
    const auto out = s.resample(1000, 1000, 5, RingSeries::Aggregate::Mean);
    QCOMPARE(out.size(), 5);
    QVERIFY(std::isnan(out[0]));
    QCOMPARE(s.resample(1000, 0, 5, RingSeries::Aggregate::Mean).size(), 5);
    QCOMPARE(s.resample(1000, 1000, 0, RingSeries::Aggregate::Mean).size(), 0);
  }

  void storeIngestsSnapshotChannelsAndSeedsHistory() {
    HistoryStore store;
    QVariantMap memory{{"total", 1000}, {"used", 600}, {"cached", 200},
                       {"swapTotal", 0}, {"swapUsed", 0}};
    QVariantList cores{QVariantMap{{"id", 0}, {"usage", 10.0}},
                       QVariantMap{{"id", 1}, {"usage", 90.0}}};
    QVariantList network{QVariantMap{{"name", "eth0"}, {"rxRate", 100.0}, {"txRate", 50.0}},
                         QVariantMap{{"name", "lo"}, {"rxRate", 1.0}, {"txRate", QVariant()}}};
    QVariantList history{QVariantMap{{"timestamp", 1000}, {"cpu", 5.0}, {"memory", 50.0},
                                     {"netRx", 7.0}, {"netTx", QVariant()}}};
    QVariantMap snapshot{{"timestamp", 2000}, {"cpu", 42.0}, {"cores", cores},
                         {"memory", memory}, {"network", network},
                         {"disks", QVariantList()}, {"history", history}};
    store.ingestSnapshot(snapshot);
    QCOMPARE(store.count("cpu"), 2); // one seeded, one live
    QCOMPARE(store.last("cpu"), 42.0);
    QCOMPARE(store.last("core.1"), 90.0);
    QCOMPARE(store.last("mem.used"), 60.0);
    QCOMPARE(store.last("mem.cached"), 20.0);
    QCOMPARE(store.last("mem.app"), 40.0); // used minus cache
    QCOMPARE(store.last("net.eth0.rx"), 100.0);
    QCOMPARE(store.last("net.rx"), 101.0);
    QCOMPARE(store.last("net.tx"), 50.0); // lo's unknown tx is not a zero
    QVERIFY(std::isnan(store.last("disk.read"))); // no disks: unknown, not 0
    QCOMPARE(store.revision(), 1);
    // A second snapshot must not re-seed or duplicate.
    snapshot["timestamp"] = 3000;
    store.ingestSnapshot(snapshot);
    QCOMPARE(store.count("cpu"), 3);
    QCOMPARE(store.latestMs(), qint64(3000));
  }
  void storeIngestsHardwareSensorsAndGpus() {
    HistoryStore store;
    QVariantMap hw{{"sensors", QVariantList{QVariantMap{{"id", "pci:1/temp1_input"}, {"value", 55.5}}}},
                   {"gpus", QVariantList{QVariantMap{{"id", "pci:2"}, {"busy", 12}, {"memoryUsed", 1}, {"memoryTotal", 4}}}}};
    store.ingestHardware(hw, 5000);
    QCOMPARE(store.last("sensor:pci:1/temp1_input"), 55.5);
    QCOMPARE(store.last("gpu.pci:2.busy"), 12.0);
    QCOMPARE(store.last("gpu.pci:2.vram"), 25.0);
    QVERIFY(std::isnan(store.last("gpu.pci:2.power"))); // not reported
  }
};

QTEST_GUILESS_MAIN(RingSeriesTest)
#include "tst_ring_series.moc"
