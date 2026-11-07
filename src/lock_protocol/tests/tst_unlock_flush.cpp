// SPDX-License-Identifier: GPL-3.0-or-later
// A full socket (EAGAIN) must not be reported as a lost unlock. A real
// wl_display runs over a socketpair whose peer stops reading, so
// wl_display_flush really returns -1/EAGAIN with the request still queued.
// The peer plays the compositor by hand: it sends ext_session_lock_v1.locked and
// later reads the byte stream to prove unlock_and_destroy was delivered once.
#include "protocol_client.h"
#include <QSignalSpy>
#include <QtTest>
#include <wayland-client.h>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <sys/socket.h>
#include <unistd.h>
#include <vector>
using namespace QindaQt::LockProtocol;

namespace {
// AGENT-NOTE: object ids are deterministic for a fresh connection: display 1,
// registry 2, manager (bound by ProtocolClient) 3, lock 4. ext_session_lock_v1
// request opcodes: destroy 0, get_lock_surface 1, unlock_and_destroy 2.
constexpr std::uint32_t lockId = 4, unlockOpcode = 2;
struct Link {
  int peer = -1;
  wl_display *display = nullptr;
  wl_registry *registry = nullptr;
  bool open() {
    int fds[2];
    if (socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, fds)) return false;
    peer = fds[1];
    const int small = 4096;
    setsockopt(fds[0], SOL_SOCKET, SO_SNDBUF, &small, sizeof small);
    setsockopt(fds[1], SOL_SOCKET, SO_RCVBUF, &small, sizeof small);
    display = wl_display_connect_to_fd(fds[0]);
    registry = display ? wl_display_get_registry(display) : nullptr;
    return registry != nullptr;
  }
  ~Link() {
    if (display) wl_display_disconnect(display);
    if (peer >= 0) ::close(peer);
  }
};
// Counts unlock_and_destroy requests addressed to the lock in a raw request stream.
int unlockRequests(const std::vector<unsigned char> &bytes) {
  int count = 0;
  for (std::size_t at = 0; at + 8 <= bytes.size();) {
    std::uint32_t id, word;
    std::memcpy(&id, &bytes[at], 4);
    std::memcpy(&word, &bytes[at + 4], 4);
    const std::uint32_t size = word >> 16, opcode = word & 0xffff;
    if (size < 8) break;
    if (id == lockId && opcode == unlockOpcode) ++count;
    at += size;
  }
  return count;
}
void drain(int fd, std::vector<unsigned char> &into) {
  unsigned char buffer[4096];
  for (;;) {
    const ssize_t got = ::recv(fd, buffer, sizeof buffer, MSG_DONTWAIT);
    if (got <= 0) return;
    into.insert(into.end(), buffer, buffer + got);
  }
}
} // namespace

class UnlockFlushTest : public QObject {
  Q_OBJECT
private Q_SLOTS:
  void aFullSocketKeepsTheUnlockPendingUntilWritable() {
    Link link;
    QVERIFY(link.open());
    ProtocolClient client(link.display, link.registry, 1);
    QVERIFY(client.available());
    std::vector<unsigned char> received;
    drain(link.peer, received); // The lock request itself.
    const std::uint32_t locked[2] = {lockId, (8u << 16) | 0u};
    QCOMPARE(::send(link.peer, locked, sizeof locked, 0), ssize_t(sizeof locked));
    QVERIFY(wl_display_dispatch(link.display) >= 0);
    QVERIFY(client.isLocked());
    QSignalSpy rejected(&client, &ProtocolClient::rejected);
    // Stop the peer reading and fill the connection until a flush reports EAGAIN.
    bool full = false;
    for (int i = 0; i < 200000 && !full; ++i) {
      wl_display_sync(link.display);
      full = wl_display_flush(link.display) < 0 && errno == EAGAIN;
    }
    QVERIFY2(full, "could not fill the socket");
    // Without the fix this returned false although the request was queued.
    QVERIFY(client.unlockAuthenticated());
    QCOMPARE(unlockRequests(received), 0); // Nothing reached the peer yet.
    // The peer starts reading: the pending flush must complete by itself.
    QElapsedTimer clock;
    clock.start();
    while (unlockRequests(received) == 0 && clock.elapsed() < 5000) {
      drain(link.peer, received);
      QTest::qWait(10);
    }
    drain(link.peer, received);
    QCOMPARE(unlockRequests(received), 1);
    QCOMPARE(rejected.size(), 0);
    // A second call never re-sends the consumed request.
    QVERIFY(!client.unlockAuthenticated());
    QTest::qWait(50);
    drain(link.peer, received);
    QCOMPARE(unlockRequests(received), 1);
  }
  void aBrokenConnectionIsAFailureNotAPendingUnlock() {
    Link link;
    QVERIFY(link.open());
    ProtocolClient client(link.display, link.registry, 1);
    std::vector<unsigned char> ignored;
    drain(link.peer, ignored);
    const std::uint32_t locked[2] = {lockId, (8u << 16) | 0u};
    QCOMPARE(::send(link.peer, locked, sizeof locked, 0), ssize_t(sizeof locked));
    QVERIFY(wl_display_dispatch(link.display) >= 0);
    ::close(link.peer);
    link.peer = -1;
    QVERIFY(!client.unlockAuthenticated()); // EPIPE: genuinely lost.
  }
};
QTEST_GUILESS_MAIN(UnlockFlushTest)
#include "tst_unlock_flush.moc"
