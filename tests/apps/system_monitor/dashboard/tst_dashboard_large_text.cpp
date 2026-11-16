// SPDX-License-Identifier: GPL-3.0-or-later
#include "dashboard_fixture.h"

#include <QQmlComponent>
#include <QQuickWindow>

using namespace QindaQt::SystemMonitor;
using namespace QindaQt::SystemMonitor::Testing;

// AGENT-NOTE: large desktop text is simulated with Tk.Density.textScale (the
// QindaTK headless theme does not follow the platform font), which scales the
// whole font ramp exactly as the owner's 13 pt desktop font does. A text scale
// of 1.45 is the 17 px body of 13 pt; 2.0 is the 24 px body of 18 pt.
class DashboardLargeTextTest : public QObject {
  Q_OBJECT
  std::unique_ptr<Environment> m_env;

  void setTextScale(double scale) {
    QQmlComponent component(&m_env->engine);
    component.setData(QByteArrayLiteral("import QtQuick\nimport QindaTK as Tk\n"
                                        "QtObject { property real s: 1\n"
                                        "Component.onCompleted: Tk.Density.textScale = s }"),
                      QUrl());
    QScopedPointer<QObject> object(component.beginCreate(m_env->engine.rootContext()));
    QVERIFY2(object != nullptr, qPrintable(component.errorString()));
    object->setProperty("s", scale);
    component.completeCreate();
  }

  static bool isStacked(QQuickView *view) { return view->rootObject()->property("stacked").toBool(); }

private Q_SLOTS:
  void initTestCase() {
    qInstallMessageHandler(collectWarnings);
    m_env = std::make_unique<Environment>();
    qmlWarnings().clear();
  }
  void cleanup() { setTextScale(1.0); }
  void cleanupTestCase() { qInstallMessageHandler(nullptr); }

  // The arrangement is chosen from the window measured in text units.
  void arrangementFollowsTextUnits_data() {
    QTest::addColumn<QSize>("size");
    QTest::addColumn<double>("scale");
    QTest::addColumn<bool>("stacked");
    QTest::newRow("720p at the reference text keeps the dock") << QSize(1280, 720) << 1.0 << false;
    QTest::newRow("800p at 13 pt stacks") << QSize(1280, 800) << 1.45 << true;
    QTest::newRow("800p at 18 pt stacks") << QSize(1280, 800) << 2.0 << true;
    QTest::newRow("1080p at 18 pt stacks") << QSize(1920, 1080) << 2.0 << true;
    QTest::newRow("1080p at 13 pt docks") << QSize(1920, 1080) << 1.45 << false;
    QTest::newRow("1440p at 18 pt docks") << QSize(2560, 1440) << 2.0 << false;
  }
  void arrangementFollowsTextUnits() {
    QFETCH(QSize, size);
    QFETCH(double, scale);
    QFETCH(bool, stacked);
    setTextScale(scale);
    QString error;
    auto view = loadDashboard(*m_env, size, &error);
    QVERIFY2(view, qPrintable(error));
    QCOMPARE(isStacked(view.get()), stacked);
    QVERIFY2(qmlWarnings().isEmpty(), qPrintable(qmlWarnings().join('\n')));
  }

  // At 18 pt on a 1280x800 window nothing may overflow sideways or be cut
  // without an ellipsis: the stacked column scrolls instead.
  void stackedPanelsHoldTheirTextAtEighteenPoints() {
    setTextScale(2.0);
    QString error;
    auto view = loadDashboard(*m_env, QSize(1280, 800), &error);
    QVERIFY2(view, qPrintable(error));
    QQuickItem *root = view->rootObject();
    QVERIFY(isStacked(view.get()));
    QStringList problems;
    int panels = 0;
    for (QQuickItem *panel : allItems(root)) {
      const QString id = panel->property("panelId").toString();
      if (id.isEmpty() || !panel->isVisible() || panel->width() <= 0) {
        continue;
      }
      ++panels;
      for (QQuickItem *item : allItems(panel)) {
        if (!item->isVisible() || item->width() <= 0 || item->opacity() <= 0) {
          continue;
        }
        const QRectF mapped = panel->mapRectFromItem(item, QRectF(0, 0, item->width(), item->height()));
        if (mapped.right() > panel->width() + 1.5 || mapped.left() < -1.5) {
          problems << QStringLiteral("%1: %2 spans %3..%4 of %5").arg(id, item->metaObject()->className())
                          .arg(mapped.left()).arg(mapped.right()).arg(panel->width());
        }
        if (item->inherits("QQuickText") && item->property("elide").toInt() == 0
            && item->property("wrapMode").toInt() == 0 && !item->property("text").toString().isEmpty()
            && item->property("contentWidth").toReal() > item->width() + 1.0) {
          problems << QStringLiteral("%1: text \"%2\" content %3 > width %4").arg(id,
                          item->property("text").toString().left(24))
                          .arg(item->property("contentWidth").toReal()).arg(item->width());
        }
      }
    }
    QVERIFY2(panels >= 7, qPrintable(QString::number(panels)));
    QVERIFY2(problems.isEmpty(), qPrintable(problems.mid(0, 12).join('\n')));
    QVERIFY2(qmlWarnings().isEmpty(), qPrintable(qmlWarnings().join('\n')));
  }
};

QTEST_MAIN(DashboardLargeTextTest)
#include "tst_dashboard_large_text.moc"
