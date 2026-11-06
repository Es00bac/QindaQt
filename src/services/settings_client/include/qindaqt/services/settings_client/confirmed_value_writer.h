// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <QObject>
#include <QVariant>
#include <memory>
namespace QindaQt::Services::SettingsClient {
class SettingsClient;
// Same-thread writer over a dedicated borrowed SettingsClient that outlives
// it. This helper is that client's sole mutation owner. A successful method
// reply is not Saved: only fresh matching same-owner/epoch/revision readback
// confirms the exact requested value. No failed/uncertain write is replayed.
class ConfirmedValueWriter final : public QObject {
  Q_OBJECT
public:
  explicit ConfirmedValueWriter(SettingsClient &, QObject *parent = nullptr);
  ~ConfirmedValueWriter() override;
  bool write(const QString &key, const QVariant &value);
  bool busy() const;
  bool confirmed() const;
  QString error() const;
Q_SIGNALS:
  void changed();
private:
  class Private;
  std::unique_ptr<Private> d;
};
}
