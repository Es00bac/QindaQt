// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <qindaqt/session/desktop_controls/screensaver_catalog.h>
#include <QObject>
#include <QUrl>
#include <QVariantMap>
#include <memory>
class QQuickWindow;
namespace QindaQt::Screensaver {
// Process-scoped visual composition, shared by every output. Owns the public
// Settings1/Power1 readers, aggregate telemetry worker and frame clock. Power1
// supplies current battery/profile/source truth; the saver never mutates it. The lock host
// supplies only catalog-validated, root-managed scenes. It never delegates
// authentication/input or allows a preference to become executable code.
class SaverEnvironment final : public QObject {
  Q_OBJECT
  Q_PROPERTY(QObject *configuration READ configuration CONSTANT)
  Q_PROPERTY(QObject *telemetry READ telemetry CONSTANT)
  Q_PROPERTY(QVariantMap readings READ readings NOTIFY readingsChanged)
  Q_PROPERTY(QObject *clock READ clock CONSTANT)
  Q_PROPERTY(QUrl scene READ scene NOTIFY changed)
  Q_PROPERTY(QString title READ title NOTIFY changed)
  Q_PROPERTY(bool telemetryRequired READ telemetryRequired NOTIFY changed)
public:
  explicit SaverEnvironment(QObject *parent = nullptr);
  ~SaverEnvironment() override;
  void setEntry(const Session::DesktopControls::ScreensaverCatalogEntry &entry);
  void attach(QQuickWindow &window);
  QObject *configuration() const;
  QObject *telemetry() const;
  QVariantMap readings() const;
  QObject *clock() const;
  QUrl scene() const;
  QString title() const;
  bool telemetryRequired() const;
Q_SIGNALS:
  void changed();
  void readingsChanged();
private:
  void reconcile();
  void updateCadence();
  class Private;
  std::unique_ptr<Private> d;
};
}
