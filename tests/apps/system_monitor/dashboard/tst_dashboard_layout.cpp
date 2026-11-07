// SPDX-License-Identifier: GPL-3.0-or-later
#include "dashboard_fixture.h"

#include <QQuickWindow>

using namespace QindaQt::SystemMonitor;
using namespace QindaQt::SystemMonitor::Testing;

namespace {

QList<QQuickItem *> panelsOf(QQuickItem *root) {
  QList<QQuickItem *> panels;
  for (auto *item : allItems(root)) {
    if (!item->property("panelId").toString().isEmpty() && item->isVisible()
        && item->width() > 0) {
      panels.append(item);
    }
  }
  return panels;
}

// True when `item` or any ancestor below `stop` is hidden or transparent.
bool effectivelyHidden(const QQuickItem *item, const QQuickItem *stop) {
  for (; item != nullptr && item != stop; item = item->parentItem()) {
    if (!item->isVisible() || item->opacity() <= 0.0 || item->width() <= 0.0
        || item->height() <= 0.0) {
      return true;
    }
  }
  return false;
}

} // namespace

// Layout must hold from 1280x720 to 3840x2160 at scale factors 1, 1.5, 2.
// CTest runs this binary once per QT_SCALE_FACTOR; the sizes below are
// LOGICAL, so at 1.5 and 2 the 1280x720 row is 1920x1080 / 2560x1440 physical.
class DashboardLayoutTest : public QObject {
  Q_OBJECT
private:
  std::unique_ptr<Environment> m_env;

private Q_SLOTS:
  void initTestCase() {
    qInstallMessageHandler(collectWarnings);
    m_env = std::make_unique<Environment>();
    qmlWarnings().clear();
  }
  void cleanupTestCase() { qInstallMessageHandler(nullptr); }

  void panelsNeverOverflowSideways_data() {
    QTest::addColumn<QSize>("size");
    QTest::newRow("720p") << QSize(1280, 720);
    QTest::newRow("1080p") << QSize(1920, 1080);
    QTest::newRow("1440p") << QSize(2560, 1440);
    QTest::newRow("4K") << QSize(3840, 2160);
  }
  void panelsNeverOverflowSideways() {
    QFETCH(QSize, size);
    QString error;
    auto view = loadDashboard(*m_env, size, &error);
    QVERIFY2(view, qPrintable(error));
    QQuickItem *root = view->rootObject();
    QCOMPARE(root->width(), qreal(size.width()));

    const QList<QQuickItem *> panels = panelsOf(root);
    // cpu, memory, disks, network, hardware, sensors (the process table is
    // the canvas and carries no panelId of this kind in every build).
    QVERIFY2(panels.size() >= 6, qPrintable(QString::number(panels.size())));

    QStringList problems;
    int inspected = 0;
    for (QQuickItem *panel : panels) {
      const QString id = panel->property("panelId").toString();
      QVERIFY2(panel->width() <= root->width() + 1, qPrintable(id));
      QVERIFY2(panel->height() <= root->height() + 1, qPrintable(id));
      // The panel's own content must fit its width: no horizontal scrolling.
      if (panel->childrenRect().width() > panel->width() + 1.0) {
        problems << QStringLiteral("%1: childrenRect %2 > width %3")
                       .arg(id).arg(panel->childrenRect().width()).arg(panel->width());
      }
      for (QQuickItem *item : allItems(panel)) {
        if (effectivelyHidden(item, panel)) {
          continue;
        }
        ++inspected;
        const QRectF mapped = panel->mapRectFromItem(item, QRectF(0, 0, item->width(), item->height()));
        if (mapped.right() > panel->width() + 1.5 || mapped.left() < -1.5) {
          problems << QStringLiteral("%1: %2 spans %3..%4 of %5")
                         .arg(id, item->metaObject()->className()).arg(mapped.left())
                         .arg(mapped.right()).arg(panel->width());
        }
        // Text must not be silently cut: either it fits or it elides on
        // purpose (labels). Wrapping text is bounded by width by definition.
        if (item->inherits("QQuickText")) {
          // Text.elide / Text.wrapMode: 0 == ElideNone / NoWrap.
          const QString shown = item->property("text").toString();
          const qreal content = item->property("contentWidth").toReal();
          if (item->property("elide").toInt() == 0 && item->property("wrapMode").toInt() == 0
              && !shown.isEmpty() && content > item->width() + 1.0) {
            problems << QStringLiteral("%1: text \"%2\" content %3 > width %4")
                           .arg(id, shown.left(24)).arg(content).arg(item->width());
          }
        }
      }
    }
    // Guard against a vacuous pass: the walk must actually see the content.
    QVERIFY2(inspected > 100, qPrintable(QString::number(inspected)));
    QVERIFY2(problems.isEmpty(), qPrintable(problems.mid(0, 12).join('\n')));
    QVERIFY2(qmlWarnings().isEmpty(), qPrintable(qmlWarnings().join('\n')));
  }

  // Using the space: a 4K window must give the core grid and sensor grid
  // more columns and the graphs more height than 720p, not the same content
  // stretched.
  void bigScreensGetMoreColumnsAndTallerGraphs() {
    QString error;
    auto small = loadDashboard(*m_env, QSize(1280, 720), &error);
    QVERIFY2(small, qPrintable(error));
    const auto columns = [](QQuickView *v, const char *objectName, const char *prop) {
      for (auto *item : allItems(v->rootObject())) {
        if (item->objectName() == QLatin1String(objectName)) {
          return item->property(prop).toInt();
        }
      }
      return -1;
    };
    const auto chartHeight = [](QQuickView *v) {
      for (auto *item : allItems(v->rootObject())) {
        if (item->objectName() == QLatin1String("cpuTrace")) {
          return item->height();
        }
      }
      return qreal(-1);
    };
    const int smallCores = columns(small.get(), "coreGrid", "columnCount");
    const qreal smallHeight = chartHeight(small.get());
    small.reset();
    auto big = loadDashboard(*m_env, QSize(3840, 2160), &error);
    QVERIFY2(big, qPrintable(error));
    QVERIFY(smallCores >= 1);
    QVERIFY2(columns(big.get(), "coreGrid", "columnCount") > smallCores,
             "4K core grid should have more columns than 720p");
    QVERIFY2(chartHeight(big.get()) > smallHeight * 1.5, "4K graph should be taller");
  }
};

QTEST_MAIN(DashboardLayoutTest)
#include "tst_dashboard_layout.moc"
