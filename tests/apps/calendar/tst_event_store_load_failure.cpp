// SPDX-License-Identifier: GPL-3.0-or-later
// Regression: a calendar file that exists but cannot be read or parsed must
// load read-only and must never be overwritten by a later mutation.
#include "model/event_store.h"

#include <KCalendarCore/Event>

#include <QFile>
#include <QFileDevice>
#include <QTemporaryDir>
#include <QTest>

#include <unistd.h>

using namespace QindaQt::Apps::Calendar;

namespace {

[[nodiscard]] CalendarInfo info(const QString &id) {
  return {.id = id, .displayName = id, .colorToken = QStringLiteral("accent"),
          .enabled = true};
}

[[nodiscard]] KCalendarCore::Event::Ptr makeEvent(const QString &uid) {
  KCalendarCore::Event::Ptr event(new KCalendarCore::Event);
  event->setUid(uid);
  event->setSummary(QStringLiteral("x"));
  event->setDtStart(QDateTime(QDate(2026, 1, 1), QTime(9, 0)));
  event->setDtEnd(QDateTime(QDate(2026, 1, 1), QTime(10, 0)));
  return event;
}

[[nodiscard]] QByteArray slurp(const QString &path) {
  QFile f(path);
  return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("<unreadable>");
}

void writeFile(const QString &path, const QByteArray &data) {
  QFile f(path);
  QVERIFY(f.open(QIODevice::WriteOnly));
  f.write(data);
}

const QByteArray garbage("this is not an icalendar file\nprecious user data\n");

} // namespace

class TestEventStoreLoadFailure final : public QObject {
  Q_OBJECT
private slots:
  void unparsableFileStaysByteIdentical();
  void unreadableFileStaysByteIdentical();
  void absentFileIsStillCreatable();
  void everyFailureIsReported();
  void reloadRecoversAfterRepair();
};

void TestEventStoreLoadFailure::unparsableFileStaysByteIdentical() {
  QTemporaryDir dir;
  QVERIFY(dir.isValid());
  EventStore store(dir.path());
  writeFile(store.calendarFilePath(QStringLiteral("bad")), garbage);
  const EventStoreLoadResult load = store.loadAll({info(QStringLiteral("bad"))});
  QCOMPARE(load.failures.size(), 1);

  const QString id = QStringLiteral("bad");
  QCOMPARE(store.addEvent(id, makeEvent(QStringLiteral("a"))).error,
           EventStoreError::Unavailable);
  QCOMPARE(store.addEvents(id, {makeEvent(QStringLiteral("b"))}).error,
           EventStoreError::Unavailable);
  QCOMPARE(store.updateEvent(id, makeEvent(QStringLiteral("a"))).error,
           EventStoreError::Unavailable);
  QCOMPARE(store.removeEvent(id, QStringLiteral("a")).error,
           EventStoreError::Unavailable);
  QCOMPARE(store.removeCalendar(id).error, EventStoreError::Unavailable);
  QCOMPARE(slurp(store.calendarFilePath(id)), garbage);
  QVERIFY(!store.loadFailure(id).isEmpty());
}

void TestEventStoreLoadFailure::unreadableFileStaysByteIdentical() {
  if (::geteuid() == 0) {
    QSKIP("root bypasses file permissions");
  }
  QTemporaryDir dir;
  QVERIFY(dir.isValid());
  EventStore store(dir.path());
  const QString id = QStringLiteral("locked");
  const QString path = store.calendarFilePath(id);
  writeFile(path, garbage);
  QVERIFY(QFile::setPermissions(path, QFileDevice::Permissions()));
  const EventStoreLoadResult load = store.loadAll({info(id)});
  QCOMPARE(load.failures.size(), 1);
  QCOMPARE(store.addEvent(id, makeEvent(QStringLiteral("a"))).error,
           EventStoreError::Unavailable);
  QVERIFY(QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::WriteOwner));
  QCOMPARE(slurp(path), garbage);
}

void TestEventStoreLoadFailure::absentFileIsStillCreatable() {
  QTemporaryDir dir;
  QVERIFY(dir.isValid());
  EventStore store(dir.path());
  const QString id = QStringLiteral("fresh");
  QVERIFY(store.loadAll({info(id)}).ok());
  QVERIFY(store.loadFailure(id).isEmpty());
  QVERIFY(store.addEvent(id, makeEvent(QStringLiteral("a"))).ok());
  QVERIFY(QFile::exists(store.calendarFilePath(id)));
  QVERIFY(store.addCalendar(info(QStringLiteral("added"))).ok());
  QVERIFY(store.addEvent(QStringLiteral("added"), makeEvent(QStringLiteral("b"))).ok());
}

void TestEventStoreLoadFailure::everyFailureIsReported() {
  QTemporaryDir dir;
  QVERIFY(dir.isValid());
  EventStore store(dir.path());
  writeFile(store.calendarFilePath(QStringLiteral("one")), garbage);
  writeFile(store.calendarFilePath(QStringLiteral("two")), garbage);
  const EventStoreLoadResult load =
      store.loadAll({info(QStringLiteral("one")), info(QStringLiteral("ok")),
                     info(QStringLiteral("two"))});
  QCOMPARE(load.failures.size(), 2);
  QCOMPARE(load.failures.at(0).calendarId, QStringLiteral("one"));
  QCOMPARE(load.failures.at(1).calendarId, QStringLiteral("two"));
  // The healthy sibling stays writable.
  QVERIFY(store.addEvent(QStringLiteral("ok"), makeEvent(QStringLiteral("a"))).ok());
}

void TestEventStoreLoadFailure::reloadRecoversAfterRepair() {
  QTemporaryDir dir;
  QVERIFY(dir.isValid());
  EventStore store(dir.path());
  const QString id = QStringLiteral("fixme");
  writeFile(store.calendarFilePath(id), garbage);
  QVERIFY(!store.loadAll({info(id)}).ok());
  QCOMPARE(store.reloadCalendar(id).error, EventStoreError::ReadFailed);
  QVERIFY(QFile::remove(store.calendarFilePath(id)));
  QVERIFY(store.reloadCalendar(id).ok());
  QVERIFY(store.addEvent(id, makeEvent(QStringLiteral("a"))).ok());
}

QTEST_APPLESS_MAIN(TestEventStoreLoadFailure)
#include "tst_event_store_load_failure.moc"
