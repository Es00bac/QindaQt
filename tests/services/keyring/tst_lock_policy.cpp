// SPDX-License-Identifier: GPL-3.0-or-later
// ADR-0467 "Never times out": the daemon only reports the native screen-lock
// state for the disclosure gate and has no code path that locks a collection.
#include "lock_policy.h"
#include <qindaqt/services/settings_service/settings_repository.h>
#include <qindaqt/settings/settings_document.h>
#include <QTest>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <functional>
#include <type_traits>
using namespace qindaqt::keyring::service;
namespace sl=QindaQt::Services::SessionLockState;
class Screen : public LockObservation {
public:
    sl::LockState value=sl::LockState::Unlocked;
    sl::LockState state() const override{return value;}
    void set(sl::LockState next){value=next;emit changed();}
};
class PolicyTest : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void reportsNativeScreenStateWithTheFixedSixKeyWireShape(){
        Screen screen;KeyringLockPolicy policy(screen);QSignalSpy changes(&policy,&KeyringLockPolicy::changed);
        auto state=policy.status();
        QCOMPARE(state.size(),6);
        QVERIFY(state.value("ScreenLockAvailable").toBool());QVERIFY(!state.value("ScreenLocked").toBool());
        screen.set(sl::LockState::Locking);QCOMPARE(changes.count(),1);
        QVERIFY(policy.status().value("ScreenLocked").toBool());QVERIFY(policy.status().value("ScreenLockAvailable").toBool());
        screen.set(sl::LockState::Unknown);QCOMPARE(changes.count(),2);
        QVERIFY(!policy.status().value("ScreenLockAvailable").toBool());QVERIFY(policy.status().value("ScreenLocked").toBool());
        screen.set(sl::LockState::Unlocked);QVERIFY(!policy.status().value("ScreenLocked").toBool());
    }
    void automaticLockingIsGoneForEveryObservedState(){
        Screen screen;KeyringLockPolicy policy(screen);
        for(const auto next:{sl::LockState::Locking,sl::LockState::Locked,sl::LockState::Unknown,sl::LockState::Unlocked}) {
            screen.set(next);
            const auto state=policy.status();
            QVERIFY(!state.value("LockOnScreenLock").toBool());
            QCOMPARE(state.value("LockAfterIdleMinutes").toInt(),0);
            QVERIFY(!state.value("IdleAvailable").toBool());
            QVERIFY(state.value("SettingsAvailable").toBool());
        }
        // KeyringLockPolicy has no enforce()/lockAll hook: the type cannot lock anything.
        static_assert(std::is_constructible_v<KeyringLockPolicy,LockObservation &>);
        static_assert(!std::is_constructible_v<KeyringLockPolicy,LockObservation &,std::function<void()>>);
    }
    void retiredPreferencesAreAbsentFromTheSchemaAndStoredValuesAreIgnored(){
        using namespace QindaQt::Settings;
        using QindaQt::Services::SettingsService::SettingsRepository;
        QString error;const auto schema=SettingsSchema::fromFile(QINDAQT_SOURCE_DIR "/data/settings/schema-v2.json",nullptr,&error);
        QVERIFY2(schema.has_value(),qPrintable(error));
        QVERIFY(!schema->contains("keyring.lockOnScreenLock"));QVERIFY(!schema->contains("keyring.lockAfterIdleMinutes"));
        for(const auto &definition:schema->definitions()) QVERIFY(!definition.key.startsWith("keyring."));
        // A user document written by an older build still loads; only the retired entries are dropped.
        const QByteArray stored=R"json({"schemaVersion":2,"layer":"user-overrides","values":{
            "keyring.lockOnScreenLock":true,"keyring.lockAfterIdleMinutes":15,"appearance.blurEnabled":false}})json";
        const auto loaded=SettingsDocumentCodec::fromJson(stored,"stored",*schema,DocumentValuePolicy::DropInvalidValues);
        QVERIFY2(loaded.ok,qPrintable(loaded.error));
        QVERIFY(!loaded.document.values.contains("keyring.lockOnScreenLock"));
        QVERIFY(!loaded.document.values.contains("keyring.lockAfterIdleMinutes"));
        QCOMPARE(loaded.document.values.value("appearance.blurEnabled").toBool(),false);
        // Nothing can write them any more.
        QTemporaryDir directory;
        SettingsRepository repository(LayeredSettings(*schema),directory.filePath("settings.json"),"epoch");
        QVERIFY(!repository.commitUserOverrides(0,{{.key="keyring.lockOnScreenLock",.remove=false,.value=true}}).ok());
        QCOMPARE(repository.revision(),quint64(0));
    }
};
QTEST_GUILESS_MAIN(PolicyTest)
#include "tst_lock_policy.moc"
