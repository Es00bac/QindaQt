// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <qindaqt/session/desktop_controls/screensaver_catalog.h>
#include <QObject>
#include <memory>
namespace QindaQt::Services::SettingsClient { class SettingsClient; }
namespace QindaQt::Screensaver {
// Per-saver declarative options, shared by Settings and both visual hosts.
// Borrows a dedicated SettingsClient. Only editor instances may write, and
// only manifest-declared primitive values survive normalization. Telemetry is
// a host requirement, never an option. No URL/code/executable comes from this
// preference document. Missing authority uses safe visual defaults only.
class SaverConfiguration final : public QObject {
  Q_OBJECT
  Q_PROPERTY(QVariantMap values READ values NOTIFY changed)
  Q_PROPERTY(QVariantList rows READ rows NOTIFY changed)
  Q_PROPERTY(bool available READ available NOTIFY changed)
  Q_PROPERTY(bool busy READ busy NOTIFY changed)
  Q_PROPERTY(bool reducedMotion READ reducedMotion NOTIFY changed)
  Q_PROPERTY(bool reducedTransparency READ reducedTransparency NOTIFY changed)
  Q_PROPERTY(double textGrowth READ textGrowth NOTIFY changed)
  Q_PROPERTY(QString errorText READ errorText NOTIFY changed)
public:
  static QStringList scopedKeys();
  SaverConfiguration(Services::SettingsClient::SettingsClient &, bool editor,
                     QObject *parent = nullptr);
  ~SaverConfiguration() override;
  void setEntry(const Session::DesktopControls::ScreensaverCatalogEntry &entry);
  QVariantMap values() const;
  QVariantList rows() const;
  bool available() const;
  bool busy() const;
  bool reducedMotion() const;
  bool reducedTransparency() const;
  // ADR-0458: max(1, fonts.pointSize * accessibility.textScale / 10), the
  // factor the shell grows its own geometry by. 1.0 until confirmed.
  double textGrowth() const;
  QString errorText() const;
  Q_INVOKABLE bool setValue(const QString &key, const QVariant &value);
  Q_INVOKABLE bool restoreDefaults();
Q_SIGNALS:
  void changed();
private:
  void reconcile();
  class Private;
  std::unique_ptr<Private> d;
};
}
