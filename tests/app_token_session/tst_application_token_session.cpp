// SPDX-License-Identifier: GPL-3.0-or-later
// ADR-0460: the shared QindaQt.Tokens publisher for QindaTK-based apps.
#include <qindaqt/app_appearance/application_appearance_controller.h>
#include <qindaqt/app_appearance/application_token_session.h>
#include <qindaqt/design_tokens/token_facade.h>
#include <qindaqt/services/settings_client/settings_client.h>
#include <qindaqt/services/settings_client/settings_transport.h>
#include <qindaqt/services/settings_protocol/settings_wire_contract.h>
#include <qindaqt/services/settings_protocol/settings_wire_status.h>

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QSignalSpy>
#include <QtTest>

using namespace QindaQt::AppAppearance;
using namespace QindaQt::Services::SettingsClient;
namespace WC = QindaQt::Services::SettingsProtocol;

namespace {
class FakeTransport final : public SettingsTransport {
  Q_OBJECT
public:
  explicit FakeTransport(bool available = true) : m_available(available) {}
  bool start(QString *error) override {
    if (!m_available && error) *error = QStringLiteral("Settings1 is not running");
    return m_available;
  }
  void stop() override {}
  void requestSnapshot(quint64 token, const QString &owner, const QStringList &) override {
    lastToken = token;
    lastOwner = owner;
  }
  void commit(quint64, const QString &, const QString &, quint64, const QVariantList &) override {
    ++commits;
  }
  void requestActivation() override {}
  void announce(const QString &owner) { emit ownerChanged(owner); }
  void invalidate(quint64 revision, const QStringList &keys) {
    emit settingsChanged(lastOwner, QStringLiteral("epoch"), revision, keys);
  }
  void reply(const QVariantMap &values, quint64 revision) {
    QVariantMap sources;
    for (auto it = values.cbegin(); it != values.cend(); ++it)
      sources.insert(it.key(), QStringLiteral("user-overrides"));
    const QVariantMap wire{
        {QLatin1StringView(WC::WireContract::FieldStatus), quint32(WC::SettingsWireStatus::Applied)},
        {QLatin1StringView(WC::WireContract::FieldWireSchemaVersion), WC::WireContract::WireSchemaVersion},
        {QLatin1StringView(WC::WireContract::FieldSettingsSchemaVersion), quint32(2)},
        {QLatin1StringView(WC::WireContract::FieldEpoch), QStringLiteral("epoch")},
        {QLatin1StringView(WC::WireContract::FieldRevision), revision},
        {QLatin1StringView(WC::WireContract::FieldValues), values},
        {QLatin1StringView(WC::WireContract::FieldSourceLayers), sources},
        {QLatin1StringView(WC::WireContract::FieldMessage), QString{}}};
    emit snapshotReceived(lastToken, lastOwner, wire);
  }
  quint64 lastToken = 0;
  QString lastOwner;
  int commits = 0;

private:
  bool m_available;
};

// Settings1 answers exactly the scoped keys, so a reply carries all ten.
QVariantMap fullValues(const QString &theme, const QString &scheme, int points) {
  return {{QStringLiteral("appearance.theme"), theme},
          {QStringLiteral("appearance.colorScheme"), scheme},
          {QStringLiteral("appearance.iconTheme"), QStringLiteral("system")},
          {QStringLiteral("fonts.family"), QStringLiteral("Sans Serif")},
          {QStringLiteral("fonts.monospaceFamily"), QStringLiteral("Monospace")},
          {QStringLiteral("fonts.pointSize"), points},
          {QStringLiteral("accessibility.textScale"), 1.0},
          {QStringLiteral("accessibility.highContrast"), false},
          {QStringLiteral("accessibility.reducedMotion"), false},
          {QStringLiteral("accessibility.reducedTransparency"), false}};
}

QStringList themeDirectories() { return {QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes")}; }

void prepare(QQmlEngine &engine) {
  engine.addImportPath(QStringLiteral(QINDAQT_BUILD_QML_IMPORT_PATH));
}

qreal bodyPoints(QindaQt::DesignTokens::TokenFacade *facade) {
  return facade->type().value(QStringLiteral("body")).toDouble();
}

QindaQt::DesignTokens::TokenFacade *facadeOf(QQmlEngine &engine) {
  return engine.singletonInstance<QindaQt::DesignTokens::TokenFacade *>("QindaQt.Tokens", "Tokens");
}
} // namespace

class ApplicationTokenSessionTest final : public QObject {
  Q_OBJECT
private slots:
  void scopedKeysAreAllInSchemaV2();
  void missingServicePublishesFallbackTokensAndNeverWrites();
  void snapshotPublishesAndFontSizeChangeRepublishes();
  void publishesBeforeTheApplicationLoadsItsRootQml();
  void publishesWithoutAnInstalledQmlModule();
  void bridgeFollowsTokensTypeBody();
};

void ApplicationTokenSessionTest::scopedKeysAreAllInSchemaV2() {
  QFile file(QStringLiteral(QINDAQT_SOURCE_DIR "/data/settings/schema-v2.json"));
  QVERIFY(file.open(QIODevice::ReadOnly));
  QStringList known;
  for (const QJsonValue &entry : QJsonDocument::fromJson(file.readAll()).object().value("settings").toArray())
    known.append(entry.toObject().value("key").toString());
  const QStringList keys = ApplicationTokenSession::scopedKeys();
  QCOMPARE(keys.size(), 10);
  for (const QString &key : keys) QVERIFY2(known.contains(key), qPrintable(key));
}

void ApplicationTokenSessionTest::missingServicePublishesFallbackTokensAndNeverWrites() {
  QQmlEngine engine;
  prepare(engine);
  FakeTransport transport(false);
  ApplicationTokenSession session(engine, transport, QStringLiteral("qinda-dark"), themeDirectories());
  QVERIFY2(session.published(), qPrintable(session.lastError()));
  QVERIFY(!session.lastError().isNull() || session.published());
  auto *facade = facadeOf(engine);
  QVERIFY(facade != nullptr);
  QVERIFY(facade->ready());
  QCOMPARE(facade->sourceThemeId(), QStringLiteral("qinda-dark"));
  // Default point size reproduces today's body ramp: it must be a real size.
  QVERIFY(bodyPoints(facade) > 0);
  QCOMPARE(transport.commits, 0);
}

void ApplicationTokenSessionTest::snapshotPublishesAndFontSizeChangeRepublishes() {
  QQmlEngine engine;
  prepare(engine);
  FakeTransport transport;
  ApplicationTokenSession session(engine, transport, QStringLiteral("qinda-dark"), themeDirectories());
  QVERIFY2(session.published(), qPrintable(session.lastError()));
  auto *facade = facadeOf(engine);
  QVERIFY(facade != nullptr);
  QSignalSpy tokensChanged(facade, &QindaQt::DesignTokens::TokenFacade::tokensChanged);
  transport.announce(QStringLiteral(":1.30"));
  QTRY_VERIFY(transport.lastToken != 0);
  transport.reply(fullValues(QStringLiteral("qinda-light"), QStringLiteral("light"), 12), 1);
  QTRY_COMPARE(facade->sourceThemeId(), QStringLiteral("qinda-light"));
  const qreal small = bodyPoints(facade);
  QVERIFY(small > 0);
  const qsizetype before = tokensChanged.count();
  quint64 token = transport.lastToken;
  transport.invalidate(2, {QStringLiteral("fonts.pointSize")});
  QTRY_VERIFY(transport.lastToken != token);
  transport.reply(fullValues(QStringLiteral("qinda-light"), QStringLiteral("light"), 18), 2);
  QTRY_VERIFY(bodyPoints(facade) > small);
  QVERIFY(tokensChanged.count() > before);
  QCOMPARE(transport.commits, 0);
}

// Every app constructs the session and then loads a root QML that imports
// QindaQt.Tokens through the QindaTK bridge. With the module in a dynamic
// plugin, a registration component left loading at that point never
// completed, so the installed r56 apps published nothing and kept the toolkit
// preset. Publication must not depend on the event loop.
void ApplicationTokenSessionTest::publishesBeforeTheApplicationLoadsItsRootQml() {
  QQmlEngine engine;
  prepare(engine);
  FakeTransport transport(false);
  ApplicationTokenSession session(engine, transport, QStringLiteral("qinda-dark"), themeDirectories());
  QVERIFY2(session.published(), qPrintable(session.lastError()));
  QQmlComponent root(&engine);
  root.setData(R"qml(
    import QtQuick
    import QindaQt.Tokens 1.0
    QtObject { readonly property bool ready: Tokens.ready }
  )qml", QUrl(QStringLiteral("inline:root-after-session.qml")));
  // setData() may finish on the type loader's thread; an app's own
  // QQmlApplicationEngine::load() waits the same way.
  QTRY_VERIFY2(root.isReady(), qPrintable(root.errorString()));
  std::unique_ptr<QObject> object(root.create());
  QVERIFY2(object != nullptr, qPrintable(root.errorString()));
  // The root's first binding pass already sees published tokens.
  QVERIFY(object->property("ready").toBool());
  QCOMPARE(facadeOf(engine)->sourceThemeId(), QStringLiteral("qinda-dark"));
}

// The session links the module's backing library, whose static registration
// provides the Tokens type, so publication does not depend on an import path
// reaching an installed qmldir. (A process without that library cannot build
// the session at all; the unavailable branch stays as a guard.)
void ApplicationTokenSessionTest::publishesWithoutAnInstalledQmlModule() {
  QQmlEngine engine;
  engine.setImportPathList({QStringLiteral("/nonexistent-qml-root")});
  FakeTransport transport(false);
  ApplicationTokenSession session(engine, transport, QStringLiteral("qinda-dark"), themeDirectories());
  QVERIFY2(session.published(), qPrintable(session.lastError()));
  QVERIFY(session.controller() != nullptr);
  QVERIFY(facadeOf(engine)->ready());
}

void ApplicationTokenSessionTest::bridgeFollowsTokensTypeBody() {
  QQmlEngine engine;
  prepare(engine);
  FakeTransport transport;
  ApplicationTokenSession session(engine, transport, QStringLiteral("qinda-dark"), themeDirectories());
  QVERIFY2(session.published(), qPrintable(session.lastError()));
  QQmlComponent component(&engine);
  component.setData(R"qml(
    import QtQuick
    import QindaTK as Tk
    import QindaTK.QindaQt
    import QindaQt.Tokens 1.0
    Item {
      QindaQtTheme { id: bridge }
      readonly property bool applied: bridge.applied
      readonly property real themeBody: Tk.Theme.font.body
      readonly property real tokenBody: Tokens.type.body
    })qml", QUrl(QStringLiteral("inline:bridge-check.qml")));
  QTRY_VERIFY2(component.isReady(), qPrintable(component.errorString()));
  std::unique_ptr<QObject> root(component.create());
  QVERIFY2(root != nullptr, qPrintable(component.errorString()));
  QVERIFY(root->property("applied").toBool());
  // QST publishes points; QindaTK converts at 96 dpi.
  QVERIFY(qAbs(root->property("themeBody").toDouble() - root->property("tokenBody").toDouble() * 96.0 / 72.0) <= 1.0);
  transport.announce(QStringLiteral(":1.31"));
  QTRY_VERIFY(transport.lastToken != 0);
  transport.reply(fullValues(QStringLiteral("qinda-dark"), QStringLiteral("dark"), 20), 1);
  QTRY_VERIFY(root->property("tokenBody").toDouble() >= 20.0);
  // QindaTK rounds to whole pixels.
  QTRY_VERIFY(qAbs(root->property("themeBody").toDouble() - root->property("tokenBody").toDouble() * 96.0 / 72.0) <= 1.0);
  QVERIFY(root->property("themeBody").toDouble() >= 26.0);
}

QTEST_MAIN(ApplicationTokenSessionTest)
#include "tst_application_token_session.moc"
