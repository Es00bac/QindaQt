// SPDX-License-Identifier: GPL-3.0-or-later
#include <qindaqt/apps/settings_appearance/theme_workbench.h>
#include <qindaqt/apps/settings_appearance/appearance_qml_composition.h>
#include <qindaqt/themes/theme_loader.h>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QQmlComponent>
#include <QQuickItem>
#include <QQuickView>
#include <QTemporaryDir>
#include <QtTest>
using namespace QindaQt;
using namespace Apps::SettingsAppearance;
class ThemeWorkbenchTests final : public QObject {
  Q_OBJECT
private Q_SLOTS:
  void savesOnlyValidatedPersonalCopiesAndPreservesOriginals() {
    QTemporaryDir root; QVERIFY(root.isValid());
    const QString source = QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes");
    QFile original(QDir(source).filePath("qinda-dark.json")); QVERIFY(original.open(QIODevice::ReadOnly)); const auto before = original.readAll();
    ThemeWorkbench editor({source}, root.filePath("personal"));
    QVERIFY(!editor.save()); QVERIFY(!editor.beginCopy("../bad"));
    QVERIFY(editor.beginCopy("qinda-dark")); QVERIFY(editor.themeId().startsWith("personal-"));
    QVERIFY(editor.setName("Harbor signal")); QVERIFY(editor.setColor("accent", "#82e0cc"));
    QVERIFY(editor.setSurface("panel", "blur", false)); QVERIFY(editor.setSurface("panel", "opacity", 1.0));
    QVERIFY(editor.setRadius("menu", 5)); QVERIFY(editor.setMotion("hover", 65, "decelerate"));
    const auto valid = editor.json();
    QVERIFY(!editor.setColor("accent", "bad-color")); QVERIFY(!editor.setColor("other", "#ffffff"));
    QVERIFY(!editor.setSurface("panel", "opacity", -1.0)); QVERIFY(!editor.setSurface("unknown", "blur", true));
    QVERIFY(!editor.setRadius("panel", 33)); QVERIFY(!editor.setMotion("hover", 1001, "linear"));
    QVERIFY(!editor.setJson("{}")); QCOMPARE(editor.json(), valid);
    QVERIFY(editor.save());
    const auto readback = Themes::ThemeLoader::fromFile(editor.savedPath()); QVERIFY2(readback.ok, qPrintable(readback.error));
    QCOMPARE(readback.theme.colors.value("accent"), QColor("#82e0cc"));
    QCOMPARE(readback.theme.surfaceRadius("menu"), 5); QCOMPARE(readback.theme.motion("hover").duration, 65);
    original.seek(0); QCOMPARE(original.readAll(), before);
  }
  void refusesSymlinkAndRetainsDraftOnInvalidText() {
    QTemporaryDir root; QVERIFY(root.isValid());
    ThemeWorkbench editor({QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes")}, root.path());
    QVERIFY(editor.beginCopy("qinda-dark")); const auto valid = editor.json();
    auto document = QJsonDocument::fromJson(valid.toUtf8()).object(); document["id"] = "qinda-dark";
    QVERIFY(!editor.setJson(QString::fromUtf8(QJsonDocument(document).toJson()))); QCOMPARE(editor.json(), valid);
    QVERIFY(!editor.setJson(QString(129 * 1024, 'x'))); QCOMPARE(editor.json(), valid);
    QFile outside(root.filePath("original.txt")); QVERIFY(outside.open(QIODevice::WriteOnly)); outside.write("preserve"); outside.close();
    QVERIFY(QFile::link(outside.fileName(), root.filePath(editor.themeId() + ".json")));
    QVERIFY(!editor.save()); QVERIFY(outside.open(QIODevice::ReadOnly)); QCOMPARE(outside.readAll(), QByteArray("preserve"));
  }
  void editorLoadsWithRealFieldsAndMaterials() {
    QTemporaryDir root; QVERIFY(root.isValid());
    ThemeWorkbench editor({QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes")}, root.path()); QVERIFY(editor.beginCopy("qinda-dark"));
    QQuickView view; view.engine()->addImportPath(QStringLiteral(QINDAQT_QML_IMPORT_PATH));
    QString error; auto *tokens = ensureTokenFacade(*view.engine(), &error); QVERIFY2(tokens, qPrintable(error));
    const auto theme = Themes::ThemeLoader::fromFile(QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes/qinda-dark.json"));
    QVERIFY(tokens->publish(theme.theme, {}, &error));
    QQmlComponent component(view.engine(), QUrl::fromLocalFile(QStringLiteral(QINDAQT_SOURCE_DIR "/src/apps/settings/appearance/qml/ThemeWorkbenchSection.qml")));
    QTRY_VERIFY(component.status() != QQmlComponent::Loading); QVERIFY2(component.isReady(), qPrintable(component.errorString()));
    std::unique_ptr<QObject> object(component.createWithInitialProperties({{QStringLiteral("workbench"), QVariant::fromValue<QObject *>(&editor)}, {QStringLiteral("busy"), false}}));
    QVERIFY2(object, qPrintable(component.errorString()));
    auto *item = qobject_cast<QQuickItem *>(object.get()); QVERIFY(item); item->setParentItem(view.contentItem()); item->setWidth(760);
    QVERIFY(object->setProperty("materialsOpen", true)); QVERIFY(object->setProperty("motionOpen", true)); QVERIFY(object->setProperty("jsonOpen", true));
    view.resize(800, 900); view.show(); QTest::qWait(60);
    QVERIFY(object->findChild<QObject *>(QStringLiteral("personalThemeName")));
    QCOMPARE(editor.surfaces().size(), 6); QCOMPARE(editor.motions().size(), 4);
    if (qEnvironmentVariableIsSet("QINDAQT_TEST_CAPTURE")) QVERIFY(view.grabWindow().save(qEnvironmentVariable("QINDAQT_TEST_CAPTURE")));
  }
};
QTEST_MAIN(ThemeWorkbenchTests)
#include "tst_theme_workbench.moc"
