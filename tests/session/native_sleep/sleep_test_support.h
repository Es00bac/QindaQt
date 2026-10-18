// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../../services/native_lock_service/private_bus.h"
#include <qindaqt/services/settings_client/settings_client.h>
#include "../../apps/settings/screensaver/screensaver_model_test_support.h"
#include <qindaqt/compositor_names/compositor_names.h>
#include <qindaqt/platform/compositor_attachment/compositor_attachment.h>
#include <qindaqt/services/native_lock_service/qt_native_lock_request.h>
#include <qindaqt/services/session_lock_state/qt_native_lock_transport.h>
#include <qindaqt/session/native_sleep/sleep_service.h>
#include "fake_logind_wire.h"
#include "private_sleep_bus.h"
#include <QDBusConnectionInterface>
#include <QDBusError>
#include <QDBusArgument>
#include <QDBusMetaType>
#include <QDBusUnixFileDescriptor>
#include <QDBusVariant>
#include <QSocketNotifier>
#include <QTemporaryDir>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <cstring>
namespace SleepTest {
using namespace QindaQt;
using namespace Session::NativeSleep;
using namespace Services::SessionLockState;
using namespace Platform::Compositor;
class FakeLogind final : public QDBusVirtualObject {
public:
  explicit FakeLogind(QDBusConnection connection) : bus(std::move(connection)) { qDBusRegisterMetaType<UserWire>(); }
  ~FakeLogind() override { for (int fd : readEnds) ::close(fd); }
  QString introspect(const QString &) const override { return {}; }
  bool handleMessage(const QDBusMessage &m, const QDBusConnection &) override {
    if (m.member() == "GetSession") {
      selectedIds.append(m.arguments().first().toString());
      if (failSessions > 0) {
        --failSessions;
        bus.send(m.createErrorReply(QDBusError::NoReply, QStringLiteral("Fixture is slow")));
        return true;
      }
      bus.send(m.createReply(QVariant::fromValue(QDBusObjectPath(path))));
    } else if (m.member() == "GetSessionByPID") {
      selectedPids.append(m.arguments().first().toUInt());
      bus.send(m.createReply(QVariant::fromValue(QDBusObjectPath(pidPath))));
    } else if (m.member() == "Get") {
      const auto property = m.arguments().at(1).toString();
      bus.send(m.createReply(QVariant::fromValue(QDBusVariant(
          property == QStringLiteral("InhibitDelayMaxUSec") ? delayBudget : QVariant(preparing)))));
    } else if (m.member() == "GetAll") {
      QVariantMap properties{{"Id", id}, {"User", QVariant::fromValue(UserWire{
          uid, QDBusObjectPath(QStringLiteral("/org/freedesktop/login1/user/_%1").arg(uid))})}};
      if (malformedUser) properties["User"] = true;
      bus.send(m.createReply(QVariant::fromValue(properties)));
    } else if (m.member() == "Inhibit") {
      inhibitors.append(m.arguments());
      if (failInhibits > 0) {
        --failInhibits;
        bus.send(m.createErrorReply(QDBusError::NoReply, QStringLiteral("Fixture is slow")));
      } else if (deferInhibit) deferredInhibit = m;
      else sendInhibit(m);
    } else if (m.member() == "SetLockedHint") {
      hints.append(m.arguments().first().toBool());
      bus.send(m.createReply());
    } else if (methodMode(m.member(), true)) {
      capabilityMethods.append(m.member());
      ++canCalls;
      if (deferCan) deferredCan = m;
      else if (unsupportedMethods.contains(m.member()))
        bus.send(m.createErrorReply(QDBusError::UnknownMethod, QStringLiteral("Fixture unsupported mode")));
      else bus.send(m.createReply(capabilityAnswers.value(m.member(), canAnswer)));
    } else if (methodMode(m.member(), false)) {
      actionMethods.append(m.member());
      ++suspendCalls;
      interactive = m.arguments().first().toBool();
      if (autoPrepare) prepare(true);
      if (deferSuspend) deferredSuspend = m;
      else if (malformedActionReply) bus.send(m.createReply(QVariant(true)));
      else bus.send(m.createReply());
    } else return false;
    return true;
  }
  void sendInhibit(const QDBusMessage &m) {
    int descriptors[2]; QVERIFY(::pipe2(descriptors, O_CLOEXEC | O_NONBLOCK) == 0);
    readEnds.append(descriptors[0]);
    QDBusUnixFileDescriptor fd(descriptors[1]); ::close(descriptors[1]);
    bus.send(m.createReply(QVariant::fromValue(fd)));
  }
  bool inhibitorClosed(qsizetype index = 0) {
    char byte; return ::read(readEnds.at(index), &byte, 1) == 0;
  }
  void signal(const QString &member, const QString &signalPath, QVariantList args = {},
              QDBusConnection *sender = nullptr) {
    auto m = QDBusMessage::createSignal(signalPath,
        signalPath == QStringLiteral("/org/freedesktop/login1")
            ? QStringLiteral("org.freedesktop.login1.Manager")
            : QStringLiteral("org.freedesktop.login1.Session"), member);
    m.setArguments(args); (sender ? *sender : bus).send(m);
  }
  void prepare(bool value, QDBusConnection *sender = nullptr) {
    preparing = value;
    signal(QStringLiteral("PrepareForSleep"), QStringLiteral("/org/freedesktop/login1"), {value}, sender);
  }
  void claim() {
    QVERIFY(bus.registerVirtualObject(QStringLiteral("/org/freedesktop/login1"), this,
                                      QDBusConnection::SubPath));
    QVERIFY(bus.registerService(QStringLiteral("org.freedesktop.login1")));
  }
  QDBusConnection bus;
  QString id = QStringLiteral("native1");
  QString path = QStringLiteral("/org/freedesktop/login1/session/_1");
  QString pidPath = path;
  quint32 uid = static_cast<quint32>(getuid());
  bool malformedUser = false, deferInhibit = false, deferCan = false, autoPrepare = false;
  bool interactive = true, preparing = false, deferSuspend = false;
  QVariant delayBudget = QVariant::fromValue<qulonglong>(5000000);
  QString canAnswer = QStringLiteral("yes");
  QHash<QString, QVariant> capabilityAnswers;
  QStringList capabilityMethods, actionMethods, unsupportedMethods;
  bool malformedActionReply = false;
  int canCalls = 0, suspendCalls = 0, failInhibits = 0, failSessions = 0;
  QStringList selectedIds;
  QList<quint32> selectedPids;
  QList<QVariantList> inhibitors;
  QList<int> readEnds;
  QList<bool> hints;
  QDBusMessage deferredInhibit, deferredCan, deferredSuspend;
};
class NativeWire final : public QDBusVirtualObject {
public:
  explicit NativeWire(QDBusConnection connection) : bus(std::move(connection)) {}
  QString introspect(const QString &) const override { return {}; }
  bool handleMessage(const QDBusMessage &m, const QDBusConnection &) override {
    if (m.interface() != QString(CompositorNames::nativeLockInterface)) return false;
    const bool request = m.member() == "RequestLockWithReceipt";
    if (!request && m.member() != "RequestStateWithReceipt") return false;
    if (request) ++requests;
    bus.send(m.createReply());
    if (omitReceipt) return true;
    auto receipt = QDBusMessage::createTargetedSignal(m.service(),
        QString(CompositorNames::nativeLockPath), QString(CompositorNames::nativeLockInterface),
        request ? QStringLiteral("lockAdmissionReceipt") : QStringLiteral("stateReceipt"));
    receipt << (wrongNonce ? QString(32, u'0') : m.arguments().first().toString());
    if (request) receipt << admit; else receipt << locked << protectedNow;
    bus.send(receipt);
    return true;
  }
  void state(bool lock, bool protection) {
    locked = lock; protectedNow = protection;
    auto m = QDBusMessage::createSignal(QString(CompositorNames::nativeLockPath),
        QString(CompositorNames::nativeLockInterface), QStringLiteral("lockedChanged"));
    m << locked; bus.send(m);
  }
  QDBusConnection bus;
  bool locked = false, protectedNow = false, admit = true, wrongNonce = false, omitReceipt = false;
  int requests = 0;
};
class NoIdle final : public Platform::Idle::IdleObservation {
public:
  void setTimeout(int) override {}
  bool available() const override { return false; }
  bool idle() const override { return false; }
  void refresh() override {}
  void revoke() override {}
};
// Every transport retry runs on these injected timers; tests fire them.
struct ManualTimers {
  QList<Platform::Recovery::ManualRecoveryTimer *> created;
  Platform::Recovery::RecoveryTimerFactory factory() {
    return [this] {
      auto timer = std::make_unique<Platform::Recovery::ManualRecoveryTimer>();
      created.append(timer.get());
      return timer;
    };
  }
  bool anyActive() const {
    for (auto *timer : created) if (timer->isActive()) return true;
    return false;
  }
};
struct Fixture {
  PrivateSleepBus broker;
  QDBusConnection supervisor = broker.connect("supervisor");
  QDBusConnection logindBus = broker.connect("logind");
  QDBusConnection compositorBus = broker.connect("compositor");
  QDBusConnection attacker = broker.connect("attacker");
  FakeLogind logind{logindBus};
  NativeWire native{compositorBus};
  QTemporaryDir directory;
  int listener = -1;
  QList<int> peers;
  std::unique_ptr<QSocketNotifier> acceptor;
  bool supervisorAdmitted = true;
  CompositorAttachment attachment{supervisor, directory.path(), [this](const QString &owner) {
    return supervisorAdmitted && owner == supervisor.baseService();
  }};
  QtNativeLockTransport nativeTransport{supervisor};
  NativeLockStateMonitor monitor{nativeTransport, [this](const QString &owner, quint64 pid) {
    const auto identity = attachment.identity();
    return identity && attachment.sameBus(supervisor) &&
        identity->compositorOwner == owner && identity->compositorPid == pid;
  }};
  Services::NativeLock::QtNativeLockRequest request{supervisor, attachment};
  ScreensaverTestSupport::FakeSettingsTransport settingsTransport;
  Services::SettingsClient::SettingsClient settings{settingsTransport, Services::LockPreferences::scopedKeys()};
  Services::LockPreferences::PreferencesProvider preferences{settings};
  NoIdle idle;
  Session::NativeLockRuntime::Runtime runtime{preferences, idle, request, monitor, nullptr};
  ManualTimers timers;
  LogindSleepTransport transport{supervisor, "native1", static_cast<quint32>(getuid()),
      static_cast<quint32>(getpid()), [this] { return supervisorAdmitted && attachment.live(); },
      static_cast<quint32>(getuid()), SleepTransportRecovery{{}, timers.factory()}};
  // Admission is event-driven: the owner reports every change (ADR-0379).
  void setAdmitted(bool value) { supervisorAdmitted = value; transport.reevaluateAdmission(); }
  // created[0] retries the logind binding, created[1] the delay/hint upkeep.
  Platform::Recovery::ManualRecoveryTimer &bindRetry() { return *timers.created.at(0); }
  Platform::Recovery::ManualRecoveryTimer &upkeepRetry() { return *timers.created.at(1); }
  SleepCoordinator coordinator{transport, runtime, monitor};
  SleepService service{supervisor, coordinator, static_cast<quint32>(getuid())};
  void startNative() {
    QVERIFY(supervisor.registerService(QStringLiteral("org.qindaqt.Session1")));
    QVERIFY(compositorBus.registerService(QString(CompositorNames::service)));
    QVERIFY(compositorBus.registerVirtualObject(QString(CompositorNames::nativeLockPath), &native));
    listener = ::socket(AF_UNIX, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
    QVERIFY(listener >= 0);
    sockaddr_un address{}; address.sun_family = AF_UNIX;
    const auto name = QFile::encodeName(directory.filePath("qindaqt-1"));
    std::memcpy(address.sun_path, name.constData(), static_cast<size_t>(name.size()) + 1);
    QVERIFY(::bind(listener, reinterpret_cast<sockaddr *>(&address), sizeof(address)) == 0);
    QVERIFY(::listen(listener, 16) == 0);
    QFile::setPermissions(directory.filePath("qindaqt-1"), QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    acceptor = std::make_unique<QSocketNotifier>(listener, QSocketNotifier::Read);
    QObject::connect(acceptor.get(), &QSocketNotifier::activated, acceptor.get(), [this] {
      int fd; while ((fd = ::accept4(listener, nullptr, nullptr, SOCK_CLOEXEC)) >= 0) peers.append(fd);
    });
    QVERIFY(attachment.attach(supervisor.baseService(), QStringLiteral("qindaqt-1"),
        PeerExpectation{compositorBus.baseService(), static_cast<quint64>(getpid())}));
    QVERIFY(monitor.start());
    settingsTransport.setValue("lock.automaticEnabled", false);
    settingsTransport.setValue("lock.onResume", true);
    settingsTransport.setValue("lock.idleTimeoutSeconds", QVariant::fromValue<qint64>(300));
    settingsTransport.setValue("lock.graceSeconds", QVariant::fromValue<qint64>(0));
    QVERIFY(settings.start()); settingsTransport.announceOwner();
    QTRY_VERIFY(settings.snapshot().has_value());
    QVERIFY(runtime.start());
    QTRY_COMPARE(monitor.state(), LockState::Unlocked);
  }
  void start() {
    startNative(); logind.claim(); coordinator.start(); QVERIFY(service.start());
    QTRY_VERIFY(transport.hasDelayInhibitor());
  }
  ~Fixture() {
    service.stop(); coordinator.stop(); runtime.stop(); monitor.stop();
    acceptor.reset();
    for (int fd : peers) ::close(fd);
    if (listener >= 0) ::close(listener);
  }
};
}
