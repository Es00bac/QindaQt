// SPDX-License-Identifier: GPL-3.0-or-later
#include "../daemon/secret_service.h"
#include "../daemon/process_prompt_provider.h"
#include "../daemon/control_server.h"
#include "../daemon/session_display_binding.h"
#include "../daemon/resident_lock_policy.h"
#include <QFileInfo>
#include <QCoreApplication>
#include <QCommandLineParser>
#include <QStandardPaths>
#include <QDir>
#include <QDBusServiceWatcher>
#include <QSocketNotifier>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <sys/signalfd.h>
#include <signal.h>
#include <unistd.h>

using namespace qindaqt::keyring::service;
namespace {
// Ends the daemon when its constructing bus disconnects; QtDBus delivers this
// local signal only to string-based slots.
class BusLoss final : public QObject {
    Q_OBJECT
public Q_SLOTS:
    void disconnected() { QCoreApplication::exit(1); }
};
}
int main(int argc,char **argv) {
    struct rlimit core{0,0};
    if (setrlimit(RLIMIT_CORE,&core) != 0 || prctl(PR_SET_DUMPABLE,0) != 0) return 2;
    sigset_t signalMask; sigemptyset(&signalMask); sigaddset(&signalMask,SIGTERM); sigaddset(&signalMask,SIGINT);
    if (sigprocmask(SIG_BLOCK,&signalMask,nullptr) != 0) return 2;
    const int signalFd = signalfd(-1,&signalMask,SFD_CLOEXEC | SFD_NONBLOCK);
    if (signalFd < 0) return 2;
    Q_INIT_RESOURCE(keyring_api);
    QCoreApplication application(argc,argv);
    QCoreApplication::setApplicationName("qindaqt-keyring");
    qInstallMessageHandler([](QtMsgType,const QMessageLogContext &,const QString &) {});
    QCommandLineParser parser; parser.addHelpOption();
    parser.addOptions({{"policy-fixture","Enable resident policy only with explicit private bus/storage/runtime roots."},
                       {"require-session-display","Require validated native session attachment before prompts."},
                       {"storage-root","Explicit collection directory.","path"},
                       {"runtime-root","Explicit private runtime directory.","path"},
                       {"private-bus","Explicit isolated bus address for qualification.","address"},
                       {"prompt-program","Explicit trusted prompt helper executable.","path"},
                       {"backup-root","Explicit directory for automatic-merge backups.","path"},
                       {"pam-helper","Executable allowed to supply sign-in tokens on the control socket.","path"}});
    parser.process(application);
    const auto directory = parser.isSet("storage-root") ? parser.value("storage-root")
        : QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/qindaqt/keyring";
    const auto helper = parser.isSet("prompt-program") ? parser.value("prompt-program")
        : QString::fromUtf8(QINDAQT_KEYRING_PROMPT_PATH);
    // ADR-0467: backups sit beside the collections, i.e. $XDG_DATA_HOME/qindaqt/keyring-backups.
    const auto backups = parser.isSet("backup-root") ? parser.value("backup-root")
        : QDir::cleanPath(QFileInfo(directory).absolutePath() + "/keyring-backups");
    // AGENT-GUARD: the production path equals the one the PAM module executes
    // (src/services/keyring/pam/CMakeLists.txt KEYRING_HELPER_PATH).
    const auto pamHelper = parser.isSet("pam-helper") ? parser.value("pam-helper")
        : QString::fromUtf8(QINDAQT_KEYRING_PAM_HELPER_PATH);
    auto bus = parser.isSet("private-bus")
        ? QDBusConnection::connectToBus(parser.value("private-bus"),"qindaqt-keyring-private")
        : QDBusConnection::sessionBus();
    if (!bus.isConnected() || !bus.registerService("org.freedesktop.secrets")) return 3;
    if (!bus.registerService(NativeInterface)) { bus.unregisterService("org.freedesktop.secrets"); return 3; }
    int result = 2;
    try {
        CollectionRepository repository(directory,backups);
        const auto runtime = parser.isSet("runtime-root") ? parser.value("runtime-root")
            : QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation) + "/qindaqt-keyring";
        const bool activated = qEnvironmentVariableIntValue("LISTEN_FDS") == 1
            && qEnvironmentVariable("LISTEN_PID").toLongLong() == getpid();
        ControlServer control(runtime,repository,activated ? 3 : -1);
        control.setTokenPeerExecutable(pamHelper);
        SessionDisplayBinding display(bus,qEnvironmentVariable("XDG_RUNTIME_DIR"),parser.isSet("require-session-display"));
        ProcessPromptProvider provider(helper,nullptr,&display);
        SecretService service(repository,provider,bus);
        QObject::connect(&control,&ControlServer::collectionStateChanged,&service,
            [&service](const QString &id) {
                service.cancelRelatedUnlock();
                service.notifyCollectionState(id);
            });
        control.setUnlockObserver([&service](const QString &id, qindaqt::keyring::SecureBuffer password) {
            service.retireLoginTokenFor(id); // The sign-in token now unlocks the default itself.
            service.unlockRelated(id,std::move(password));
        });
        control.setRejectedTokenObserver([&service](const QString &id, qindaqt::keyring::SecureBuffer token) {
            service.retainRejectedLoginToken(id,std::move(token));
        });
        QObject::connect(&control,&ControlServer::loginTokenInvalidated,&service,
            [&service] { service.discardLoginToken(); });
        if (!bus.registerVirtualObject(Root,&service,QDBusConnection::SubPath)) return 2;
        const bool fixture=parser.isSet("policy-fixture");
        if(fixture && (!parser.isSet("private-bus") || !parser.isSet("storage-root") || !parser.isSet("runtime-root"))) return 2;
        std::unique_ptr<ResidentLockPolicy> policy;
        if(fixture || (!parser.isSet("storage-root") && !parser.isSet("runtime-root") && !parser.isSet("private-bus")))
            policy=std::make_unique<ResidentLockPolicy>(service,display,bus);
        service.mergeUnlockedCollections(); // ADR-0467: a no-op until something is unlocked.
        QSocketNotifier ending(signalFd,QSocketNotifier::Read);
        QObject::connect(&ending,&QSocketNotifier::activated,&application,[&] {
            signalfd_siginfo info{};
            if (::read(signalFd,&info,sizeof(info)) == static_cast<ssize_t>(sizeof(info))) application.quit();
        });
        // AGENT-NOTE (ADR-0379): authority loss is an event. The superseded
        // 250 ms GetNameOwner poll added four blocking daemon calls per second
        // for the whole session; losing the name or the bus now ends the daemon
        // as soon as the daemon reports it.
        QDBusServiceWatcher authority(QStringLiteral("org.freedesktop.secrets"),bus,
            QDBusServiceWatcher::WatchForOwnerChange);
        QObject::connect(&authority,&QDBusServiceWatcher::serviceOwnerChanged,&application,
            [&bus,&application](const QString &,const QString &,const QString &owner) {
                if (owner != bus.baseService()) application.exit(1);
            });
        BusLoss busLoss;
        if (!bus.connect(QString(),QStringLiteral("/org/freedesktop/DBus/Local"),
                QStringLiteral("org.freedesktop.DBus.Local"),QStringLiteral("Disconnected"),
                &busLoss,SLOT(disconnected())) || !bus.isConnected()) return 2;
        result = application.exec();
        bus.unregisterObject(Root,QDBusConnection::UnregisterTree);
        // Destruction retires all stored/volatile secret pages before releasing names.
    } catch (const std::exception &) { result = 2; }
    bus.unregisterService(NativeInterface); bus.unregisterService("org.freedesktop.secrets");
    close(signalFd); return result;
}
#include "main.moc"
