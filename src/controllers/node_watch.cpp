// SPDX-License-Identifier: GPL-3.0-or-later
#include "node_watch_p.h"
#include <QFile>
#include <QSocketNotifier>
#include <cstring>
#include <sys/inotify.h>
#include <unistd.h>

namespace QindaQt::Controllers {
namespace {
constexpr uint32_t WatchMask = IN_OPEN | IN_CLOSE_WRITE | IN_CLOSE_NOWRITE | IN_DELETE_SELF;
}
NodeWatch::NodeWatch() : m_fd(inotify_init1(IN_CLOEXEC | IN_NONBLOCK)) {
    if (m_fd < 0) return;
    m_notifier = std::make_unique<QSocketNotifier>(m_fd, QSocketNotifier::Read);
    connect(m_notifier.get(), &QSocketNotifier::activated, this, &NodeWatch::drain);
}
NodeWatch::~NodeWatch() {
    m_notifier.reset();
    // Closing the descriptor drops every watch it holds.
    if (m_fd >= 0) ::close(m_fd);
}
void NodeWatch::track(const QSet<QString> &paths) {
    if (m_fd < 0) return;
    for (auto it = m_paths.begin(); it != m_paths.end();) {
        if (paths.contains(it.value())) { ++it; continue; }
        inotify_rm_watch(m_fd, it.key());
        it = m_paths.erase(it);
    }
    for (const auto &path : paths) {
        // AGENT-GUARD: never skip a path because it was watched before. A
        // reconnect recreates the node at the same path and only a fresh
        // inotify_add_watch() reaches the new inode; skipping it left a game
        // that opened the reconnected pad unnoticed until the next poll.
        const int watch = inotify_add_watch(m_fd, QFile::encodeName(path).constData(), WatchMask);
        if (watch >= 0) m_paths.insert(watch, path);
    }
}
QSet<QString> NodeWatch::watched() const {
    QSet<QString> result;
    for (const auto &path : m_paths) result.insert(path);
    return result;
}
void NodeWatch::drain() {
    alignas(inotify_event) char buffer[4096];
    bool relevant = false;
    for (;;) {
        const auto size = ::read(m_fd, buffer, sizeof(buffer));
        if (size <= 0) break;
        for (ssize_t offset = 0; offset + static_cast<ssize_t>(sizeof(inotify_event)) <= size;) {
            inotify_event event;
            std::memcpy(&event, buffer + offset, sizeof(event));
            offset += static_cast<ssize_t>(sizeof(event) + event.len);
            // Events were lost: something may have opened a node.
            if (event.mask & IN_Q_OVERFLOW) { relevant = true; continue; }
            const auto known = m_paths.constFind(event.wd);
            // A watch that track() removed reports IN_IGNORED; that is not use.
            if (known == m_paths.constEnd()) continue;
            relevant = true;
            // The node was deleted and the kernel dropped this watch with its
            // inode; the next track() watches whichever node has the path now.
            if (event.mask & IN_IGNORED) m_paths.erase(known);
        }
    }
    if (relevant) Q_EMIT activity();
}
} // namespace QindaQt::Controllers
