// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <QtCore/QHash>
#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QTimer>
#include <QtCore/QtTypes>
#include <QtDBus/QDBusConnection>
#include <QtDBus/QDBusMessage>

#include <memory>
#include <optional>

class QDBusServiceWatcher;

namespace QindaQt::Services::SessionActions {

enum class SessionAction : quint8 {
    Lock,
    Logout,
    Suspend,
    Reboot,
    PowerOff,
    Hibernate, // Append-only: preserve the existing public enum values.
    HybridSleep,
    SuspendThenHibernate,
    Sleep, // Per-source preferred mode; explicit Suspend remains explicit.
};

enum class ActionStatus : quint8 {
    Succeeded,
    Rejected,
    Unavailable,
    Busy,
    Uncertain,
};

struct SessionActionAvailability final {
    bool lock = false;
    bool logout = false;
    bool suspend = false;
    bool reboot = false;
    bool powerOff = false;
    bool hibernate = false;
    bool hybridSleep = false;
    bool suspendThenHibernate = false;
    bool sleep = false;

    [[nodiscard]] bool operator==(const SessionActionAvailability &) const = default;
};

struct SessionActionResult final {
    quint64 requestId = 0;
    SessionAction action = SessionAction::Lock;
    ActionStatus status = ActionStatus::Unavailable;
    QString reasonCode;
};

// GUI-thread asynchronous client for the three platform authorities used by
// session controls and the supervisor-owned protected Sleep1 handoff. Both bus connections are injected and borrowed by value;
// tests may point them at one private broker. Owner changes trigger one
// coalesced refresh, never a recurring poll.
//
// AGENT-CONTRACT (ADR-0379): service owners are cached from watcher events
// (plus one asynchronous lookup at start); the client never makes a blocking
// bus call and never changes a connection's shared interface timeout. A
// refresh runs only on start, an owner change, a real Sleep1.Changed or a
// ScreenPower1 AvailabilityChanged; a burst collapses into at most one
// running refresh plus one follow-up. Absent services are not queried.
//
// AGENT-CONTRACT: cached capability results are presentation facts only. Lock
// repeats its interface probe and every Can* action repeats its admission query
// against the exact current unique owner. One request may be live and its
// bounded deadline never replays an uncertain mutation.
class SessionActionsClient final : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool canLock READ canLock NOTIFY availabilityChanged)
    Q_PROPERTY(bool canLogout READ canLogout NOTIFY availabilityChanged)
    Q_PROPERTY(bool canSuspend READ canSuspend NOTIFY availabilityChanged)
    Q_PROPERTY(bool canReboot READ canReboot NOTIFY availabilityChanged)
    Q_PROPERTY(bool canPowerOff READ canPowerOff NOTIFY availabilityChanged)
    Q_PROPERTY(bool canHibernate READ canHibernate NOTIFY availabilityChanged)
    Q_PROPERTY(bool canHybridSleep READ canHybridSleep NOTIFY availabilityChanged)
    Q_PROPERTY(bool canSuspendThenHibernate READ canSuspendThenHibernate NOTIFY availabilityChanged)
    Q_PROPERTY(bool canSleep READ canSleep NOTIFY availabilityChanged)
    Q_PROPERTY(bool canScreenOff READ canScreenOff NOTIFY availabilityChanged)
    Q_PROPERTY(bool pending READ pending NOTIFY pendingChanged)
    Q_PROPERTY(QString feedback READ feedback NOTIFY feedbackChanged)

public:
    static constexpr int RefreshTimeoutMilliseconds = 3'000;
    static constexpr int ActionTimeoutMilliseconds = 20'000;

    SessionActionsClient(QDBusConnection sessionBus,
                         QDBusConnection systemBus,
                         QObject *parent = nullptr);
    ~SessionActionsClient() override;

    void start();
    void stop();
    void refresh();

    [[nodiscard]] const SessionActionAvailability &availability() const noexcept;
    [[nodiscard]] bool canLock() const noexcept;
    [[nodiscard]] bool canLogout() const noexcept;
    [[nodiscard]] bool canSuspend() const noexcept;
    [[nodiscard]] bool canReboot() const noexcept;
    [[nodiscard]] bool canPowerOff() const noexcept;
    [[nodiscard]] bool canHibernate() const noexcept;
    [[nodiscard]] bool canHybridSleep() const noexcept;
    [[nodiscard]] bool canSuspendThenHibernate() const noexcept;
    [[nodiscard]] bool canSleep() const noexcept;
    [[nodiscard]] bool canScreenOff() const noexcept { return m_screenOffAvailable; }
    [[nodiscard]] bool pending() const noexcept;
    [[nodiscard]] QString feedback() const;

    Q_INVOKABLE bool requestLock();
    Q_INVOKABLE bool requestLogout();
    Q_INVOKABLE bool requestSuspend();
    Q_INVOKABLE bool requestReboot();
    Q_INVOKABLE bool requestPowerOff();
    Q_INVOKABLE bool requestHibernate();
    Q_INVOKABLE bool requestHybridSleep();
    Q_INVOKABLE bool requestSuspendThenHibernate();
    Q_INVOKABLE bool requestSleep();
    // Persistent Power1-owned lid cause. Cancel on reopen, lineage/source loss
    // or stop; wake ends this episode and never automatically reacquires it.
    bool requestScreenOff(quint64 powerEpoch);
    void releaseScreenOff();
    Q_INVOKABLE void clearFeedback();

Q_SIGNALS:
    void availabilityChanged();
    void pendingChanged();
    void feedbackChanged();
    void actionFinished(const QindaQt::Services::SessionActions::SessionActionResult &result);
    void screenOffFinished(QindaQt::Services::SessionActions::ActionStatus status);
    void screenOffEnded();

private Q_SLOTS:
    void sleepAvailabilityChanged(const QDBusMessage &message);
    void screenPowerChanged(const QDBusMessage &message);
    void screenPowerEnded(const QDBusMessage &message);

private:
    struct RefreshQuery;
    struct PendingAction {
        quint64 requestId = 0;
        SessionAction action = SessionAction::Lock;
        QString owner;
        quint64 authorityEpoch = 0;
        bool mutationDispatched = false;
    };

    void scheduleRefresh();
    void refreshAvailability();
    void queryLegacySleepAvailability(const std::shared_ptr<RefreshQuery> &query, const QString &owner);
    void completeRefresh(const std::shared_ptr<RefreshQuery> &query);
    void publishAvailability(const SessionActionAvailability &availability);
    [[nodiscard]] bool requestAction(SessionAction action);
    void authorizeLock();
    void authorizeLogout();
    void authorizeLogind();
    void authorizeSuspend();
    void dispatchMutation();
    void completePending(ActionStatus status, const QString &reasonCode);
    void publishFeedback(QString feedback);
    [[nodiscard]] bool cachedAvailable(SessionAction action) const noexcept;
    [[nodiscard]] QString currentOwner(SessionAction action) const;
    [[nodiscard]] quint64 authorityEpoch(SessionAction action) const noexcept;
    [[nodiscard]] bool authorityMatches(const PendingAction &request) const;
    void advanceAuthorityEpoch(SessionAction action);
    QString currentScreenPowerOwner() const;
    void refreshScreenOffAvailability();
    void finishScreenOff(ActionStatus status);
    void installWatcher(QDBusServiceWatcher *&slot, const char *service,
                        const QDBusConnection &connection, SessionAction authority);
    void noteOwner(const QString &key, const QString &owner);
    void resolveInitialOwner(const QDBusConnection &connection, const QString &key,
                             const QString &service);
    void verifyScreenPowerOwner();
    [[nodiscard]] QString cachedOwner(const QString &key) const;
    [[nodiscard]] bool refreshInFlight() const noexcept;
    void refreshFinished();

    QDBusConnection m_sessionBus;
    QDBusConnection m_systemBus;
    QDBusServiceWatcher *m_sessionWatcher = nullptr;
    QDBusServiceWatcher *m_screenSaverWatcher = nullptr;
    QDBusServiceWatcher *m_logindWatcher = nullptr;
    QDBusServiceWatcher *m_sleepWatcher = nullptr;
    QDBusServiceWatcher *m_screenPowerWatcher = nullptr;
    QTimer m_screenDeadline;
    QString m_screenOwner, m_screenId;
    quint64 m_screenSerial = 0;
    bool m_screenPending = false, m_screenOffAvailable = false;
    QTimer m_refreshDebounce;
    QTimer m_refreshDeadline;
    QTimer m_actionDeadline;
    SessionActionAvailability m_availability;
    std::optional<PendingAction> m_pending;
    QString m_feedback;
    quint64 m_refreshSerial = 0;
    quint64 m_nextRequestId = 0;
    quint64 m_screenSaverEpoch = 0;
    quint64 m_sessionEpoch = 0;
    quint64 m_logindEpoch = 0;
    quint64 m_sleepEpoch = 0;
    // Owner cache keyed by well-known name; the system-bus logind owner uses
    // the "system:" prefix. Serials fence the start-up lookups against newer
    // watcher events.
    QHash<QString, QString> m_owners;
    QHash<QString, quint64> m_ownerSerials;
    QString m_screenPowerVerified;
    quint64 m_screenPowerCheck = 0;
    quint64 m_inFlightSerial = 0;
    bool m_refreshAgain = false;
    bool m_running = false;
};

} // namespace QindaQt::Services::SessionActions

Q_DECLARE_METATYPE(QindaQt::Services::SessionActions::SessionAction)
Q_DECLARE_METATYPE(QindaQt::Services::SessionActions::ActionStatus)
Q_DECLARE_METATYPE(QindaQt::Services::SessionActions::SessionActionAvailability)
Q_DECLARE_METATYPE(QindaQt::Services::SessionActions::SessionActionResult)
