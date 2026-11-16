// SPDX-License-Identifier: GPL-3.0-or-later
// ADR-0456: appearance.density rides its own purpose-scoped SettingsClient.
// An older Settings1 rejects the unknown key; that must cost only density.
#include <QGuiApplication>
#include <QSignalSpy>
#include <QtTest>
#include <qindaqt/app_appearance/application_appearance_controller.h>
#include <qindaqt/app_appearance/density_preference.h>
#include <qindaqt/design_tokens/token_facade.h>
#include <qindaqt/services/settings_client/settings_client.h>
#include <qindaqt/services/settings_client/settings_transport.h>
#include <qindaqt/services/settings_protocol/settings_wire_contract.h>
#include <qindaqt/services/settings_protocol/settings_wire_status.h>

using namespace QindaQt::AppAppearance;
using namespace QindaQt::Services::SettingsClient;
namespace WC = QindaQt::Services::SettingsProtocol;

class FakeTransport final : public SettingsTransport {
  Q_OBJECT
public:
  bool start(QString *) override { return true; }
  void stop() override {}
  void requestSnapshot(quint64 token, const QString &owner,
                       const QStringList &) override {
    lastToken = token;
    lastOwner = owner;
  }
  void commit(quint64, const QString &, const QString &, quint64,
              const QVariantList &) override {}
  void requestActivation() override {}
  void announce(const QString &owner) { emit ownerChanged(owner); }
  void reply(const QVariantMap &values) {
    QVariantMap sources;
    for (auto it = values.cbegin(); it != values.cend(); ++it)
      sources.insert(it.key(), QStringLiteral("user-overrides"));
    const QVariantMap wire{
        {QLatin1StringView(WC::WireContract::FieldStatus),
         quint32(WC::SettingsWireStatus::Applied)},
        {QLatin1StringView(WC::WireContract::FieldWireSchemaVersion),
         WC::WireContract::WireSchemaVersion},
        {QLatin1StringView(WC::WireContract::FieldSettingsSchemaVersion),
         quint32(2)},
        {QLatin1StringView(WC::WireContract::FieldEpoch), QStringLiteral("epoch")},
        {QLatin1StringView(WC::WireContract::FieldRevision), quint64(1)},
        {QLatin1StringView(WC::WireContract::FieldValues), values},
        {QLatin1StringView(WC::WireContract::FieldSourceLayers), sources},
        {QLatin1StringView(WC::WireContract::FieldMessage), QString{}}};
    emit snapshotReceived(lastToken, lastOwner, wire);
  }
  void rejectUnknownKey() {
    emit requestFailed(lastToken, lastOwner,
                       QStringLiteral("org.qindaqt.Settings1.UnknownKey"),
                       QStringLiteral("unknown key appearance.density"));
  }
  quint64 lastToken = 0;
  QString lastOwner;
};

class DensityPreferenceTest final : public QObject {
  Q_OBJECT
private slots:
  void defaultsToStandardAndFollowsConfirmedValue();
  void unknownTokenAndWrongTypeRetainTheLastValue();
  void unknownKeyRejectionKeepsThemeAndFontsAndStandardDensity();
  void scopeIsExactlyTheDensityKey();
};

static void bring(FakeTransport &transport, SettingsClient &client,
                  const QVariantMap &values) {
  QVERIFY(client.start());
  transport.announce(QStringLiteral(":1.7"));
  QTRY_VERIFY(transport.lastToken != 0);
  transport.reply(values);
  QTRY_COMPARE(client.state(), ClientState::Ready);
}

void DensityPreferenceTest::defaultsToStandardAndFollowsConfirmedValue() {
  FakeTransport transport;
  SettingsClient client(transport, DensityPreference::scopedKeys());
  DensityPreference density(client);
  QCOMPARE(density.densityId(), QStringLiteral("standard"));
  QSignalSpy changes(&density, &DensityPreference::densityChanged);
  bring(transport, client, {{QStringLiteral("appearance.density"), QStringLiteral("compact")}});
  QCOMPARE(density.densityId(), QStringLiteral("compact"));
  QCOMPARE(changes.count(), 1);
}

void DensityPreferenceTest::unknownTokenAndWrongTypeRetainTheLastValue() {
  for (const QVariant &hostile : {QVariant(QStringLiteral("gigantic")), QVariant(3)}) {
    FakeTransport transport;
    SettingsClient client(transport, DensityPreference::scopedKeys());
    DensityPreference density(client);
    QSignalSpy changes(&density, &DensityPreference::densityChanged);
    bring(transport, client, {{QStringLiteral("appearance.density"), hostile}});
    QCOMPARE(density.densityId(), QStringLiteral("standard"));
    QCOMPARE(changes.count(), 0);
  }
}

void DensityPreferenceTest::unknownKeyRejectionKeepsThemeAndFontsAndStandardDensity() {
  FakeTransport mainTransport;
  SettingsClient mainClient(mainTransport,
                            {QStringLiteral("appearance.theme"), QStringLiteral("appearance.colorScheme"),
                             QStringLiteral("fonts.pointSize")});
  FakeTransport densityTransport;
  SettingsClient densityClient(densityTransport, DensityPreference::scopedKeys());
  ApplicationAppearanceController controller(
      mainClient, {QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes")}, QStringLiteral("qinda-dark"));
  controller.followDensity(densityClient);
  QCOMPARE(controller.densityId(), QStringLiteral("standard"));

  QVERIFY(mainClient.start());
  mainTransport.announce(QStringLiteral(":1.20"));
  QTRY_VERIFY(mainTransport.lastToken != 0);
  mainTransport.reply({{QStringLiteral("appearance.theme"), QStringLiteral("qinda-dark")},
                       {QStringLiteral("appearance.colorScheme"), QStringLiteral("system")},
                       {QStringLiteral("fonts.pointSize"), 14.0}});
  QTRY_COMPARE(mainClient.state(), ClientState::Ready);

  // The older service refuses the density-only snapshot.
  QVERIFY(densityClient.start());
  densityTransport.announce(QStringLiteral(":1.20"));
  QTRY_VERIFY(densityTransport.lastToken != 0);
  densityTransport.rejectUnknownKey();
  QTRY_VERIFY(densityClient.state() != ClientState::Ready);

  QCOMPARE(controller.densityId(), QStringLiteral("standard"));
  QCOMPARE(controller.themeId(), QStringLiteral("qinda-dark"));
  QCOMPARE(controller.accessibilityInputs().basePointSize, 14.0);

  // Publication carries the standard density to the facade.
  QindaQt::DesignTokens::TokenFacade facade;
  QString error;
  QVERIFY2(controller.publishTokens(facade, &error), qPrintable(error));
  QCOMPARE(facade.density(), QStringLiteral("standard"));
  QCOMPARE(facade.size().value(QStringLiteral("control")).toDouble(), 56.0);
}

void DensityPreferenceTest::scopeIsExactlyTheDensityKey() {
  QCOMPARE(DensityPreference::scopedKeys(), QStringList{QStringLiteral("appearance.density")});
}

int main(int argc, char **argv) {
  qputenv("QT_QPA_PLATFORM", "offscreen");
  QGuiApplication app(argc, argv);
  DensityPreferenceTest test;
  return QTest::qExec(&test, argc, argv);
}
#include "tst_density_preference.moc"
