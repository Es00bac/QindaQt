// SPDX-License-Identifier: GPL-3.0-or-later
#include "qindaqt/services/notification_presentation/presentation_token_channel.h"

#include <qindaqt/platform/service_watchdog/systemd_watchdog.h>

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QFile>
#include <QTextStream>
#include <QTimer>
#include <QtDBus/QDBusConnection>
#include <QtDBus/QDBusInterface>
#include <QtDBus/QDBusReply>

#include <algorithm>
#include <chrono>
#include <csignal>
#include <fcntl.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <unistd.h>

using namespace QindaQt::Services::NotificationPresentation;

namespace {

int abortMarkerDescriptor = -1;

// Test-only: record that SIGABRT arrived, then die of it so the supervisor sees
// a real abort exit. Only async-signal-safe calls.
void onAbort(int)
{
    static constexpr char Line[] = "abort\n";
    [[maybe_unused]] const ssize_t written = ::write(abortMarkerDescriptor, Line, sizeof(Line) - 1);
    ::signal(SIGABRT, SIG_DFL);
    ::raise(SIGABRT);
}

// Which launch of the shell this is: the number of "shell" lines in the token
// log, which every start appends to before it gets here.
int shellGeneration(const QString &tokenLog)
{
    QFile log(tokenLog);
    if (tokenLog.isEmpty() || !log.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return 1;
    }
    int generation = 0;
    for (const QByteArray &line : log.readAll().split('\n')) {
        generation += line.startsWith("shell ") ? 1 : 0;
    }
    return std::max(generation, 1);
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication application(argc, argv);
    QCommandLineParser parser;
    parser.addOptions({
        {QStringLiteral("presentation-token-fd"), QStringLiteral("Token descriptor"),
         QStringLiteral("descriptor")},
        {QStringLiteral("compositor-pid"), QStringLiteral("Compositor pid"),
         QStringLiteral("pid")},
        {QStringLiteral("development-evidence-predecessor-pid"),
         QStringLiteral("Prior shell pid"), QStringLiteral("pid")},
        {QStringLiteral("profile"), QStringLiteral("Profile marker"),
         QStringLiteral("id")},
        {QStringLiteral("theme"), QStringLiteral("Theme marker"),
         QStringLiteral("id")},
        {QStringLiteral("liveness-fd"), QStringLiteral("Liveness descriptor"),
         QStringLiteral("descriptor")},
        {QStringLiteral("liveness-interval-ms"), QStringLiteral("Liveness interval"),
         QStringLiteral("milliseconds")},
        {QStringLiteral("quick-exit"), QStringLiteral("Exit immediately")},
        {QStringLiteral("hold"), QStringLiteral("Wait for a parent-death test")},
    });
    if (!parser.parse(application.arguments())) {
        return 2;
    }
    bool valid = false;
    const int descriptor =
        parser.value(QStringLiteral("presentation-token-fd")).toInt(&valid);
    if (!valid || descriptor < 3) {
        return 3;
    }
    const auto result = PresentationTokenChannel::readAndClose(descriptor);
    if (!result.ok()) {
        return 4;
    }
    const bool shellRole = parser.isSet(QStringLiteral("compositor-pid"));
    if (shellRole) {
        const qint64 processId =
            parser.value(QStringLiteral("compositor-pid")).toLongLong(&valid);
        if (!valid || processId <= 1) {
            return 5;
        }
    }
    QTextStream(stdout) << "token-channel-ok "
                        << (shellRole ? "shell" : "host") << '\n';
    // Test-only evidence that every generation received the same session
    // token: one line per start with a digest, never the token itself.
    const QString tokenLog = qEnvironmentVariable("QINDAQT_TEST_TOKEN_LOG");
    if (!tokenLog.isEmpty()) {
        QFile log(tokenLog);
        if (log.open(QIODevice::Append | QIODevice::Text)) {
            const QByteArray digest = QCryptographicHash::hash(
                result.token->toHex().toUtf8(), QCryptographicHash::Sha256).toHex();
            QTextStream(&log) << (shellRole ? "shell " : "host ")
                              << QCoreApplication::applicationPid() << ' '
                              << QString::fromLatin1(digest) << '\n';
        }
    }
    // The production supervisor always passes --profile to the shell helper,
    // so this test-only marker lets process tests keep both generations alive
    // without adding a recovery knob to the production API.
    const bool hold = parser.isSet(QStringLiteral("hold"))
        || parser.value(QStringLiteral("profile"))
               == QLatin1String("test-hold-shell");
    if (shellRole
        && qEnvironmentVariable("QINDAQT_TEST_SESSION1_LOGOUT")
               == QLatin1String("1")) {
        QTimer::singleShot(150, &application, [&application] {
            QDBusInterface session(QStringLiteral("org.qindaqt.Session1"),
                                   QStringLiteral("/org/qindaqt/Session1"),
                                   QStringLiteral("org.qindaqt.Session1"),
                                   QDBusConnection::sessionBus());
            const QDBusReply<bool> canLogout = session.call(QStringLiteral("CanLogout"));
            if (!canLogout.isValid() || !canLogout.value()) {
                application.exit(8);
                return;
            }
            session.asyncCall(QStringLiteral("Logout"));
        });
    }
    if (shellRole) {
        // Fault injection for the supervisor's hang detection (ADR-0445).
        // QINDAQT_TEST_SHELL_FAULT=hang: ping normally, then block the main
        // thread; =silent: never ping. Only the first
        // QINDAQT_TEST_SHELL_FAULT_GENERATIONS launches (default 1) misbehave,
        // so the replacement is a healthy shell.
        const QString fault = qEnvironmentVariable("QINDAQT_TEST_SHELL_FAULT");
        bool generationsValid = false;
        const int faultGenerations =
            qEnvironmentVariableIntValue("QINDAQT_TEST_SHELL_FAULT_GENERATIONS", &generationsValid);
        const bool faulty = !fault.isEmpty()
            && shellGeneration(tokenLog) <= (generationsValid ? faultGenerations : 1);
        const QString abortMarker = qEnvironmentVariable("QINDAQT_TEST_SHELL_ABRT_MARKER");
        if (!fault.isEmpty() || !abortMarker.isEmpty()) {
            // AGENT-GUARD: the liveness tests abort this helper on purpose. A
            // real core dump per run would add an entry (and, with a zero core
            // limit alone, still a journal record: systemd-coredump is piped
            // regardless of RLIMIT_CORE) to the host's core store for every run,
            // and on a loaded machine the dump is slow enough to race the
            // supervisor's escalation to SIGKILL. A non-dumpable process is never
            // dumped; it still dies of the signal.
            const rlimit noCores{0, 0};
            (void)::setrlimit(RLIMIT_CORE, &noCores);
            (void)::prctl(PR_SET_DUMPABLE, 0);
        }
        if (qEnvironmentVariable("QINDAQT_TEST_SHELL_IGNORE_ABRT") == QLatin1String("1")) {
            ::signal(SIGABRT, SIG_IGN);
        } else if (!abortMarker.isEmpty()) {
            abortMarkerDescriptor = ::open(abortMarker.toLocal8Bit().constData(),
                                           O_WRONLY | O_APPEND | O_CREAT | O_CLOEXEC, 0600);
            ::signal(SIGABRT, onAbort);
        }
        if (parser.isSet(QStringLiteral("liveness-fd")) && !(faulty && fault == QLatin1String("silent"))) {
            bool intervalValid = false;
            const int interval = parser.value(QStringLiteral("liveness-interval-ms")).toInt(&intervalValid);
            QindaQt::Platform::ServiceWatchdog::SystemdWatchdog::engageOnDescriptor(
                &application, parser.value(QStringLiteral("liveness-fd")).toInt(),
                std::chrono::milliseconds{intervalValid ? interval : 10'000});
        }
        if (faulty && fault == QLatin1String("hang")) {
            QTimer::singleShot(qEnvironmentVariableIntValue("QINDAQT_TEST_SHELL_FAULT_AFTER_MS"),
                               &application, [] {
                                   for (;;) {
                                       ::pause(); // a deadlocked GUI thread
                                   }
                               });
        }
    }
    const int lifetime = hold
        ? 120'000
        : (parser.isSet(QStringLiteral("quick-exit")) || shellRole ? 20 : 120'000);
    QTimer::singleShot(lifetime, &application, &QCoreApplication::quit);
    return application.exec();
}
