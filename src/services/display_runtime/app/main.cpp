// SPDX-License-Identifier: GPL-3.0-or-later

#include <qindaqt/services/display_journal/file_journal_store.h>
#include <qindaqt/services/display_runtime/resident_display_runtime.h>
#include <qindaqt/platform/service_watchdog/systemd_watchdog.h>
#include <qindaqt/services/display_runtime/state_root.h>
#include <qindaqt/services/display_service/display_service_ports.h>
#include <qindaqt/services/display_writer/production_output_management_port.h>

#include "../src/session_wayland_display_p.h"

#include <QtCore/QCommandLineOption>
#include <QtCore/QCommandLineParser>
#include <QtCore/QCoreApplication>
#include <QtCore/QElapsedTimer>
#include <QtCore/QEventLoop>
#include <QtCore/QUuid>
#include <QtDBus/QDBusConnection>

using namespace QindaQt;

namespace
{

class SystemMonotonicClock final : public DisplayTransaction::MonotonicClock
{
public:
    SystemMonotonicClock() { m_timer.start(); }

    quint64 nowMilliseconds() const noexcept override
    {
        return static_cast<quint64>(m_timer.elapsed());
    }

private:
    QElapsedTimer m_timer;
};

} // namespace

int main(int argc, char **argv)
{
    QCoreApplication application(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("qindaqt-display-service"));
    QCoreApplication::setApplicationVersion(QStringLiteral(QINDAQT_VERSION));
    QCoreApplication::setOrganizationDomain(QStringLiteral("qindaqt.org"));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("QindaQt Display1 resident service"));
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption stateRootOption(
        QStringLiteral("state-root"),
        QStringLiteral("Use an explicit existing QindaQt state directory."),
        QStringLiteral("path"));
    parser.addOption(stateRootOption);
    parser.process(application);

    DisplayRuntime::StateRootSelection stateRoot =
        DisplayRuntime::selectStateRoot(
            {.explicitPath = parser.value(stateRootOption),
             .systemdStateDirectory = qEnvironmentVariable("STATE_DIRECTORY"),
             .xdgStateHome = qEnvironmentVariable("XDG_STATE_HOME"),
             .home = qEnvironmentVariable("HOME")});
    if (stateRoot.accepted() && parser.value(stateRootOption).isEmpty()) {
        // AGENT-CONTRACT: direct activation on QindaQt's private bus receives
        // no systemd StateDirectory. Prepare the implicit per-user root (or
        // resolve its compatibility link) before D5 performs final checks.
        stateRoot = DisplayRuntime::prepareImplicitStateRoot(stateRoot);
    }
    if (!stateRoot.accepted()) {
        qCritical("Display1 state-root selection failed: %s",
                  qPrintable(stateRoot.reasonCode));
        return 2;
    }

    auto journalStore =
        std::make_unique<DisplayJournal::FileJournalStore>(stateRoot.path);
    const DisplayJournal::LoadResult loaded = journalStore->load();
    if (loaded.status == DisplayJournal::LoadStatus::Rejected) {
        // AGENT-GUARD: A rejected pathname may be the only recovery evidence.
        // Do not start the Wayland writer or clear/quarantine the file.
        qCritical("Display1 journal load rejected: %s",
                  qPrintable(loaded.reasonCode));
        return 3;
    }
    std::optional<DisplayTransaction::Journal> startupJournal;
    if (loaded.loaded()) {
        startupJournal = loaded.journal;
    }

    QDBusConnection sessionConnection = QDBusConnection::sessionBus();
    QDBusConnection systemConnection = QDBusConnection::systemBus();
    if (!sessionConnection.isConnected() || !systemConnection.isConnected()) {
        qCritical("Display1 requires connected session and system buses");
        return 4;
    }
    // AGENT-GUARD: Display1 lineage belongs to the constructing session bus.
    // A bus replacement terminates the process instead of reusing epochs.
    if (!sessionConnection.connect(
            QString{}, QStringLiteral("/org/freedesktop/DBus/Local"),
            QStringLiteral("org.freedesktop.DBus.Local"),
            QStringLiteral("Disconnected"), &application, SLOT(quit()))) {
        qCritical("Display1 could not bind constructing-bus lifetime");
        return 4;
    }

    // AGENT-NOTE (ADR-0379): activation can precede qindaqt-session's
    // WAYLAND_DISPLAY publication (KWin -> NightLight -> Display1 at login).
    // Wait, bounded, for the session's socket instead of exiting status 4.
    DisplayRuntime::WaylandDisplayWait displayWait(
        sessionConnection, qEnvironmentVariable("WAYLAND_DISPLAY"),
        qEnvironmentVariable("XDG_RUNTIME_DIR"));
    {
        QEventLoop waiting;
        QObject::connect(&displayWait, &DisplayRuntime::WaylandDisplayWait::done,
                         &waiting, &QEventLoop::quit);
        displayWait.start();
        if (!displayWait.finished()) {
            waiting.exec();
        }
    }
    if (displayWait.display().isEmpty()) {
        qCritical("Display1 found no session Wayland display after %d attempts: %s",
                  displayWait.attempts(), qPrintable(displayWait.failure()));
        return 4;
    }
    if (displayWait.attempts() > 1) {
        qInfo("Display1 waited for the session Wayland display %s",
              qPrintable(displayWait.display()));
    }

    auto writer = std::make_unique<DisplayWriter::WriterTransactionPort>(
        DisplayWriter::makeProductionOutputManagementPort(displayWait.display()),
        std::move(journalStore));
    DisplayRuntime::ResidentDisplayRuntime runtime(
        DisplayService::makeCompositorInventorySource(sessionConnection),
        std::move(writer), DisplayRuntime::makeQtSessionSafetyPort(
                               sessionConnection, systemConnection),
        std::make_unique<SystemMonotonicClock>(),
        [] { return QUuid::createUuid().toString(QUuid::WithoutBraces); },
        sessionConnection, {}, {}, std::move(startupJournal));
    QObject::connect(&runtime, &DisplayRuntime::ResidentDisplayRuntime::fatalError,
                     &application, [&application](const QString &reasonCode) {
                         // AGENT-GUARD: "resident-name-already-owned" means a
                         // live sibling already provides Display1 -- not a
                         // failure of this process. Exiting nonzero here
                         // would have systemd's Restart=on-failure retry a
                         // start that can only ever fail the same way again
                         // while the sibling lives, looping until
                         // StartLimitBurst; exit 0 lets the unit settle
                         // once, with the reason on the record.
                         if (reasonCode
                             == QStringLiteral("resident-name-already-owned")) {
                             qInfo("Display1 startup stopped: "
                                   "org.qindaqt.Display1 is already owned by "
                                   "a live sibling process");
                             application.exit(0);
                             return;
                         }
                         qCritical("Display1 runtime authority failed: %s",
                                   qPrintable(reasonCode));
                         application.exit(1);
                     });
    const DisplayRuntime::RuntimeStartStatus status = runtime.start();
    if (status != DisplayRuntime::RuntimeStartStatus::Started) {
        qCritical("Display1 runtime startup failed with status %u",
                  static_cast<unsigned int>(status));
        return 5;
    }
    QObject::connect(&application, &QCoreApplication::aboutToQuit, &runtime,
                     &DisplayRuntime::ResidentDisplayRuntime::stop);
    // AGENT-CONTRACT (ADR-0445): with WatchdogSec= in this service's unit,
    // systemd restarts the service when this event loop stops pinging, so a
    // hung main thread ends in a restart instead of a silent dead service.
    // Inert without systemd's watchdog contract (activation without a unit,
    // tests). Keep it on the thread that serves the D-Bus requests.
    QindaQt::Platform::ServiceWatchdog::SystemdWatchdog::engage(&application);
    return QCoreApplication::exec();
}
