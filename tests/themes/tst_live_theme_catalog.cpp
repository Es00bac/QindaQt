// SPDX-License-Identifier: GPL-3.0-or-later
#include <qindaqt/themes/live_theme_catalog.h>
#include <qindaqt/themes/theme_catalog.h>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QTemporaryDir>
#include <QtTest>
using namespace QindaQt::Themes;
namespace {
QJsonObject source() {
  QFile file(QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes/qinda-dark.json"));
  if (!file.open(QIODevice::ReadOnly)) return {};
  return QJsonDocument::fromJson(file.readAll()).object();
}
bool write(const QString &path, const QByteArray &bytes) {
  QSaveFile file(path); return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit();
}
QByteArray encoded(const QJsonObject &value) { return QJsonDocument(value).toJson(); }
}
class LiveThemesTests final : public QObject {
  Q_OBJECT
private Q_SLOTS:
  void atomicChangesReloadSameIdAndMalformedEditsRetainTheGeneration() {
    QTemporaryDir root; QVERIFY(root.isValid()); const auto path = root.filePath("qinda-dark.json");
    auto document = source(); QVERIFY(!document.isEmpty()); QVERIFY(write(path, encoded(document)));
    LiveThemeCatalog catalog({root.path()}); QCOMPARE(catalog.themes().size(), 1);
    QSignalSpy changes(&catalog, &LiveThemeCatalog::changed);
    auto colors = document.value("colors").toObject(); colors["accent"] = "#83ddc5"; document["colors"] = colors;
    QVERIFY(write(path, encoded(document)));
    QTRY_COMPARE(catalog.themes().first().colors.value("accent"), QColor("#83ddc5"));
    const auto published = catalog.themes().first().toVariantMap();
    QVERIFY(write(path, "{broken")); QTRY_VERIFY(!catalog.error().isEmpty());
    QCOMPARE(catalog.themes().first().toVariantMap(), published);
    const auto count = changes.size(); QTest::qWait(300); QCOMPARE(changes.size(), count);
    colors["accent"] = "#eebb77"; document["colors"] = colors; QVERIFY(write(path, encoded(document)));
    QTRY_COMPARE(catalog.themes().first().colors.value("accent"), QColor("#eebb77"));
    QTRY_VERIFY(catalog.error().isEmpty());
    ThemeCatalog selection; QVERIFY(selection.replaceValidatedThemes(catalog.themes()));
    QSignalSpy current(&selection, &ThemeCatalog::currentChanged);
    auto changed = catalog.themes(); changed[0].colors["accent"] = QColor("#aabbcc");
    QVERIFY(selection.replaceValidatedThemes(changed)); QCOMPARE(current.size(), 1);
    QCOMPARE(selection.current().value("id").toString(), QStringLiteral("qinda-dark"));
    QVERIFY(selection.replaceValidatedThemes(changed)); QCOMPARE(current.size(), 1);
  }
  void missingPersonalRootIsDiscoveredAndHigherPrecedenceWins() {
    QTemporaryDir root; QVERIFY(root.isValid()); const auto base = root.filePath("base");
    const auto personal = root.filePath("user/qindaqt/themes"); QVERIFY(QDir().mkpath(base));
    auto document = source(); QVERIFY(write(QDir(base).filePath("qinda-dark.json"), encoded(document)));
    LiveThemeCatalog catalog({personal, base}); QCOMPARE(catalog.themes().size(), 1);
    QVERIFY(QDir().mkpath(personal)); document["name"] = "Personal overlay";
    QVERIFY(write(QDir(personal).filePath("qinda-dark.json"), encoded(document)));
    QTRY_COMPARE(catalog.themes().first().name, QStringLiteral("Personal overlay"));
    QVERIFY(QFile::remove(QDir(personal).filePath("qinda-dark.json")));
    QTRY_COMPARE(catalog.themes().first().name, source().value("name").toString());
  }
};
QTEST_GUILESS_MAIN(LiveThemesTests)
#include "tst_live_theme_catalog.moc"
