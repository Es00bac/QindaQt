// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QHash>
#include <QObject>
#include <QSet>
#include <QString>
#include <memory>

class QSocketNotifier;

namespace QindaQt::Controllers {
// Wakes consumer observation when any process opens or closes one of the
// connected controllers' device nodes (ADR-0397, ADR-0428), so a game that
// opens a pad is classified before it can receive leaked desktop input. The
// periodic poll remains the fallback for anything this cannot watch.
//
// inotify watches inodes, not paths. A reconnect deletes the old node (the
// kernel then drops its watch with IN_IGNORED) and creates a new inode at the
// same path, which needs a new watch. track() therefore adds every requested
// path on each call; re-adding a live watch returns the same descriptor and
// opens no node, so calling it on every discovery and poll is cheap.
//
// Ownership: owns one inotify descriptor and its notifier. Threading: the
// owning (compositor GUI) thread only. Errors: without inotify, or for a path
// that is missing or unreadable, nothing is watched until a later track().
class NodeWatch final : public QObject {
    Q_OBJECT
public:
    NodeWatch();
    ~NodeWatch() override;
    NodeWatch(const NodeWatch &) = delete;
    NodeWatch &operator=(const NodeWatch &) = delete;
    // Watch exactly `paths` from now on: add new and recreated nodes and
    // remove the watches of paths that are no longer requested.
    void track(const QSet<QString> &paths);
    // Requested paths that currently have a live kernel watch.
    QSet<QString> watched() const;
Q_SIGNALS:
    // A tracked node was opened, closed or deleted, or the kernel's event
    // queue overflowed. Watches that track() removes are never reported.
    void activity();
private:
    void drain();
    int m_fd = -1;
    std::unique_ptr<QSocketNotifier> m_notifier;
    QHash<int, QString> m_paths; // live watch descriptor -> requested path
};
} // namespace QindaQt::Controllers
