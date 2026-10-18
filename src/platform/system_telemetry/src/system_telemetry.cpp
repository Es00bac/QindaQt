// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qindaqt/platform/system_telemetry/system_telemetry.h>
#include <QThread>
#include <QTimer>
#include <time.h>
namespace QindaQt::Platform::Telemetry {
namespace {
qint64 bootMilliseconds() {
  timespec now{};
  return clock_gettime(CLOCK_BOOTTIME, &now) == 0
      ? qint64(now.tv_sec) * 1000 + now.tv_nsec / 1000000 : -1;
}
}
class SystemTelemetry::Private {
public:
  explicit Private(ReaderRoots r) : roots(std::move(r)) { timer.setSingleShot(false); }
  ReaderRoots roots;
  QThread thread;
  QObject *worker = nullptr;
  QTimer timer;
  std::unique_ptr<LinuxTelemetryReader> reader;
  QVariantMap readings;
  QVariantList cpuHistory;
  quint64 generation = 0;
  bool running = false, pending = false, publishedFresh = false;
};
SystemTelemetry::SystemTelemetry(ReaderRoots roots, QObject *parent)
    : QObject(parent), d(std::make_unique<Private>(std::move(roots))) {
  connect(&d->timer, &QTimer::timeout, this, &SystemTelemetry::refresh);
}
SystemTelemetry::~SystemTelemetry() { stop(); }
QVariantMap SystemTelemetry::readings() const { return d->readings; }
bool SystemTelemetry::running() const { return d->running; }
bool SystemTelemetry::fresh() const {
  if (!d->running) return false;
  const auto age=sampleAgeMilliseconds();
  return age >= 0 && age <= 3000;
}
qint64 SystemTelemetry::sampleAgeMilliseconds() const {
  if (!d->readings.contains("sampleBootMilliseconds")) return -1;
  const auto now=bootMilliseconds(),sample=d->readings.value("sampleBootMilliseconds").toLongLong();
  return now<0 || sample<0 || now<sample ? -1 : now-sample;
}
void SystemTelemetry::start(int intervalMilliseconds) {
  d->timer.setInterval(qBound(500, intervalMilliseconds, 5000));
  if (d->running) { d->timer.start(); return; }
  ++d->generation; d->running = true;
  d->worker = new QObject;
  d->worker->moveToThread(&d->thread);
  connect(&d->thread, &QThread::finished, d->worker, &QObject::deleteLater);
  d->thread.start(QThread::LowPriority);
  d->timer.start(); refresh(); Q_EMIT changed();
}
void SystemTelemetry::stop() {
  if (!d->running) return;
  d->running = false; ++d->generation; d->timer.stop();
  d->thread.quit(); d->thread.wait();
  d->worker = nullptr; d->reader.reset(); d->pending = false;
  d->readings.clear(); d->cpuHistory.clear(); Q_EMIT changed();
  Q_EMIT sampleAgeChanged();
  d->publishedFresh = false;
}
void SystemTelemetry::refresh() {
  Q_EMIT sampleAgeChanged();
  const bool current = fresh();
  if (current != d->publishedFresh) { d->publishedFresh = current; Q_EMIT changed(); }
  if (!d->running || d->pending || !d->worker) return;
  d->pending = true; const auto generation = d->generation;
  QMetaObject::invokeMethod(d->worker, [this, generation] {
    if (!d->reader) d->reader = std::make_unique<LinuxTelemetryReader>(d->roots);
    auto values = d->reader->sample(bootMilliseconds());
    QMetaObject::invokeMethod(this, [this, generation, values = std::move(values)]() mutable {
      if (!d->running || generation != d->generation) return;
      d->pending = false;
      if (values.contains("cpuUsagePercent")) {
        d->cpuHistory.append(values.value("cpuUsagePercent"));
        while (d->cpuHistory.size() > 60) d->cpuHistory.removeFirst();
      }
      values.insert("cpuHistory", d->cpuHistory);
      d->readings = std::move(values); d->publishedFresh = fresh(); Q_EMIT changed(); Q_EMIT sampleAgeChanged();
    }, Qt::QueuedConnection);
  }, Qt::QueuedConnection);
}
}
