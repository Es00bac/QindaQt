// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <QObject>
#include <QString>
#include <QVariantMap>
#include <memory>
namespace QindaQt::Platform::Telemetry {
struct ReaderRoots final {
  QString proc = QStringLiteral("/proc");
  QString sys = QStringLiteral("/sys");
  // Hosts with an authoritative battery service disable direct firmware reads.
  // Some ACPI capacity reads stall the whole GPU even from a worker thread.
  bool batteryViaSysfs = true;
};
// Blocking aggregate Linux reader: run on a worker, never a UI/render thread.
// Explicit roots permit offline fixtures;
// production callers use the defaults. No process inventory, identifiers,
// addresses, credentials, subprocesses or external network requests are read.
// Unknown metrics are absent, never synthesized as zero. Rates require two
// monotonic samples with the same device and cannot span suspend (>10 s).
class LinuxTelemetryReader final {
public:
  explicit LinuxTelemetryReader(ReaderRoots roots = {});
  ~LinuxTelemetryReader();
  QVariantMap sample(qint64 bootMilliseconds);
private:
  class Private;
  std::unique_ptr<Private> d;
};
// GUI-thread read-only presentation model. One owned worker performs all proc/
// sysfs work, with at most one queued sample; a busy renderer cannot accumulate
// requests. stop joins the worker before destruction. The model and its roots
// are process-scoped, shared by all output windows, never by the compositor.
class SystemTelemetry final : public QObject {
  Q_OBJECT
  Q_PROPERTY(QVariantMap readings READ readings NOTIFY changed)
  Q_PROPERTY(bool running READ running NOTIFY changed)
  Q_PROPERTY(bool fresh READ fresh NOTIFY changed)
  Q_PROPERTY(qint64 sampleAgeMilliseconds READ sampleAgeMilliseconds NOTIFY sampleAgeChanged)
public:
  explicit SystemTelemetry(ReaderRoots roots = {}, QObject *parent = nullptr);
  ~SystemTelemetry() override;
  QVariantMap readings() const;
  bool running() const;
  bool fresh() const;
  // CLOCK_BOOTTIME age, including suspend; -1 before a sample or after stop.
  // The host sampling tick publishes age even while a worker is pending.
  qint64 sampleAgeMilliseconds() const;
  void start(int intervalMilliseconds = 1000);
  void stop();
  void refresh();
Q_SIGNALS:
  void changed();
  void sampleAgeChanged();
private:
  class Private;
  std::unique_ptr<Private> d;
};
}
