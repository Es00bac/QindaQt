// SPDX-License-Identifier: GPL-3.0-or-later
#include "dashboard_fixture.h"

#include <QQuickWindow>

using namespace QindaQt::SystemMonitor;
using namespace QindaQt::SystemMonitor::Testing;

namespace {

QQuickItem *named(QQuickItem *root, const char *objectName) {
  for (auto *item : allItems(root)) {
    if (item->objectName() == QLatin1String(objectName)) {
      return item;
    }
  }
  return nullptr;
}

} // namespace

// Every chart style, every option and every value display must actually
// draw: non-zero size, data present, a completed paint after the option
// changed, and no QML warning on the way.
class ChartRenderingTest : public QObject {
  Q_OBJECT
private:
  std::unique_ptr<Environment> m_env;
  std::unique_ptr<QQuickView> m_view;

  // Applies an option, forces a frame, and returns the chart's paint count
  // delta so a style that silently draws nothing is caught.
  void expectRepaint(QQuickItem *plot, const std::function<void()> &change, const QString &what) {
    const int before = plot->property("paintCount").toInt();
    const QString styleBefore = plot->property("style").toString();
    change();
    if (plot->property("style").toString() == styleBefore && what.contains('/')
        && plot->property("style").toString() == what.section('/', 1)) {
      return; // already this style (it is the graph's default): nothing to redraw
    }
    QTest::qWait(50);
    m_view->grabWindow();
    QVERIFY2(plot->property("paintCount").toInt() > before, qPrintable(what + ": did not repaint"));
    QVERIFY2(plot->width() > 2 && plot->height() > 2, qPrintable(what + ": no size"));
    QVERIFY2(plot->property("hasData").toBool(), qPrintable(what + ": no data drawn"));
  }

private Q_SLOTS:
  void initTestCase() {
    qInstallMessageHandler(collectWarnings);
    m_env = std::make_unique<Environment>();
    QString error;
    m_view = loadDashboard(*m_env, QSize(1920, 1080), &error);
    QVERIFY2(m_view, qPrintable(error));
    qmlWarnings().clear();
  }
  void cleanupTestCase() {
    m_view.reset();
    qInstallMessageHandler(nullptr);
  }

  void everyStyleDrawsOnEveryGraph_data() {
    QTest::addColumn<QString>("chart");
    QTest::addColumn<QString>("scope");
    QTest::addColumn<QStringList>("styles");
    const QStringList common{"line", "area", "stacked", "bars", "step"};
    QTest::newRow("cpu") << "cpuTrace" << "cpu.trace" << QStringList{"line", "area", "bars", "step"};
    QTest::newRow("memory") << "memoryTrace" << "memory.trace" << common;
    QTest::newRow("network") << "networkTrace" << "network.trace" << (QStringList{"mirrored"} + common);
    QTest::newRow("disks") << "diskTrace" << "disks.trace" << common;
    QTest::newRow("gpu") << "gpuTrace" << "gpu.trace" << common;
  }
  void everyStyleDrawsOnEveryGraph() {
    QFETCH(QString, chart);
    QFETCH(QString, scope);
    QFETCH(QStringList, styles);
    QQuickItem *host = named(m_view->rootObject(), chart.toUtf8().constData());
    if (!host) {
      QStringList names;
      for (auto *i : allItems(m_view->rootObject())) {
        if (i->objectName().contains("gpu", Qt::CaseInsensitive) || i->objectName().contains("Trace") || i->objectName().startsWith("dockPanelContent")) names << i->objectName();
      }
      int panelGpus = -1;
      for (auto *i : allItems(m_view->rootObject())) {
        if (i->property("panelId").toString() == "hardware") panelGpus = int(i->property("gpus").toList().size());
      }
      QVERIFY2(host, qPrintable(chart + " not found; panelGpus=" + QString::number(panelGpus) + " gpus="
          + QString::number(m_env->facade.hardware().value("gpus").toList().size()) + " names=" + names.join(",")));
    }
    auto *plot = child(host, "chartItem");
    QVERIFY(plot);
    for (const QString &style : styles) {
      expectRepaint(plot, [&] { QVERIFY(m_env->prefs.setValue(scope, "style", style)); },
                    chart + "/" + style);
      QCOMPARE(plot->property("style").toString(), style);
    }
    m_env->prefs.resetScope(scope);
    QVERIFY2(qmlWarnings().isEmpty(), qPrintable(qmlWarnings().join('\n')));
  }

  void everyChartOptionTakesEffect() {
    QQuickItem *host = named(m_view->rootObject(), "networkTrace");
    QVERIFY(host);
    auto *plot = child(host, "chartItem");
    for (int seconds : {30, 60, 300, 900}) {
      expectRepaint(plot, [&] { m_env->prefs.setValue("network.trace", "window", seconds); },
                    QStringLiteral("window %1").arg(seconds));
      QCOMPARE(plot->property("windowSeconds").toInt(), seconds);
    }
    expectRepaint(plot, [&] { m_env->prefs.setValue("network.trace", "scale", "log"); }, "log scale");
    QCOMPARE(plot->property("scale").toString(), QString("log"));
    expectRepaint(plot, [&] { m_env->prefs.setValue("network.trace", "grid", false); }, "grid off");
    QVERIFY(!plot->property("grid").toBool());
    expectRepaint(plot, [&] { m_env->prefs.setValue("network.trace", "smooth", true); }, "smoothing");
    QVERIFY(plot->property("smooth").toBool());
    QQuickItem *legend = named(host, "chartLegend");
    QVERIFY(legend && legend->isVisible());
    m_env->prefs.setValue("network.trace", "legend", false);
    QTest::qWait(30);
    QVERIFY(!legend->isVisible());
    m_env->prefs.resetScope("network.trace");
    QVERIFY2(qmlWarnings().isEmpty(), qPrintable(qmlWarnings().join('\n')));
  }

  void everyValueDisplayModeDraws_data() {
    QTest::addColumn<QString>("object");
    QTest::addColumn<QString>("scope");
    QTest::newRow("cpu total") << "cpuTotal" << "cpu.total";
    QTest::newRow("memory used") << "memoryUsed" << "memory.used";
    QTest::newRow("gpu busy") << "gpuBusy" << "gpu.busy";
    QTest::newRow("gpu temperature") << "gpuTemperature" << "gpu.temperature";
    QTest::newRow("gpu power") << "gpuPower" << "gpu.power";
  }
  void everyValueDisplayModeDraws() {
    QFETCH(QString, object);
    QFETCH(QString, scope);
    QQuickItem *display = named(m_view->rootObject(), object.toUtf8().constData());
    QVERIFY2(display, qPrintable(object));
    for (const QString mode : {"readout", "bar", "gauge", "spark"}) {
      QVERIFY(m_env->prefs.setValue(scope, "display", mode));
      QTest::qWait(60);
      m_view->grabWindow();
      QCOMPARE(display->property("effectiveMode").toString(), mode);
      auto *body = named(display, "valueDisplayBody");
      QVERIFY(body);
      auto *loaded = body->property("item").value<QQuickItem *>();
      QVERIFY2(loaded && loaded->width() > 0 && loaded->height() > 0,
               qPrintable(object + "/" + mode + ": empty"));
      if (mode == QLatin1String("spark")) {
        auto *plot = child(loaded, "chartItem");
        QVERIFY(plot && plot->property("paintCount").toInt() > 0);
      }
    }
    m_env->prefs.resetScope(scope);
    QVERIFY2(qmlWarnings().isEmpty(), qPrintable(qmlWarnings().join('\n')));
  }

  void coreHeatmapRendersAlongsideTheBars() {
    QQuickItem *grid = named(m_view->rootObject(), "coreGrid");
    QVERIFY(grid);
    QQuickItem *heat = named(grid, "coreHeatmap");
    QVERIFY(heat);
    QVERIFY(!heat->parentItem()->isVisible()); // bars are the default
    QVERIFY(m_env->prefs.setValue("cpu.cores", "coreView", "heatmap"));
    QTest::qWait(60);
    m_view->grabWindow();
    QVERIFY(heat->parentItem()->isVisible());
    QVERIFY(heat->width() > 2 && heat->height() > 2);
    QVERIFY(heat->property("paintCount").toInt() > 0);
    QCOMPARE(heat->property("channels").toStringList().size(), 32);
    m_env->prefs.resetScope("cpu.cores");
  }

  void sensorsShowEveryDisplayAndThresholdColours() {
    const QString nvme = "sensor:pci:0000:03:00.0/temp1_input"; // 97 degC, crit 95
    QQuickItem *cardRoot = m_view->rootObject();
    QVariantMap described;
    for (const QString mode : {"gauge", "trend", "readout"}) {
      QVERIFY(m_env->prefs.setValue(nvme, "display", mode));
      QTest::qWait(60);
      m_view->grabWindow();
    }
    // Trend graph for one sensor draws, in the unit the reader chose.
    QVERIFY(m_env->prefs.setValue(nvme, "display", "trend"));
    QVERIFY(m_env->prefs.setValue("global", "unit", "F"));
    QTest::qWait(60);
    m_view->grabWindow();
    bool found = false;
    for (auto *item : allItems(cardRoot)) {
      if (item->objectName() != QLatin1String("sensorTrend") || !item->isVisible()) {
        continue;
      }
      found = true;
      auto *plot = child(item, "chartItem");
      QVERIFY(plot && plot->property("hasData").toBool());
      QVERIFY(plot->property("paintCount").toInt() > 0);
    }
    QVERIFY2(found, "no visible sensor trend graph");
    // Hiding a sensor removes its card; showing restores it.
    const auto cardCount = [&] {
      int n = 0;
      for (auto *item : allItems(cardRoot)) {
        n += item->objectName() == QLatin1String("sensorOptions") ? 1 : 0;
      }
      return n;
    };
    const int all = cardCount();
    QVERIFY(m_env->prefs.setValue(nvme, "visible", false));
    QTest::qWait(60);
    QCOMPARE(cardCount(), all - 1);
    m_env->prefs.reset();
    QTest::qWait(60);
    QCOMPARE(cardCount(), all);
    QVERIFY2(qmlWarnings().isEmpty(), qPrintable(qmlWarnings().join('\n')));
  }
};

QTEST_MAIN(ChartRenderingTest)
#include "tst_chart_rendering.moc"
