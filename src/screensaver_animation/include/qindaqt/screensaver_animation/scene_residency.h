// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <QObject>
#include <QStringList>
#include <array>

namespace QindaQt::Animation {
// GUI-thread passive two-slot policy. The caller owns images, decoding and time.
// request() is atomic; available() must include the exact assigned key so late
// decoder completions cannot approve a replacement. Empty/oversized requests
// are ignored. Existing shown content is retained until its replacement is ready.
class SceneResidency : public QObject {
  Q_OBJECT
  Q_PROPERTY(QStringList keys READ keys NOTIFY changed)
  Q_PROPERTY(int shownSlot READ shownSlot NOTIFY changed)
  Q_PROPERTY(int requestedSlot READ requestedSlot NOTIFY changed)
  Q_PROPERTY(QString shownKey READ shownKey NOTIFY changed)
  Q_PROPERTY(bool currentReady READ currentReady NOTIFY changed)
public:
  explicit SceneResidency(QObject *parent = nullptr);
  QStringList keys() const;
  int shownSlot() const;
  int requestedSlot() const;
  QString shownKey() const;
  bool currentReady() const;
  Q_INVOKABLE void request(const QString &current, const QString &next);
  Q_INVOKABLE void available(int slot, const QString &key, bool ready);
Q_SIGNALS:
  void changed();
private:
  void assign(int slot, const QString &key);
  void settle();
  std::array<QString,2> m_keys;
  std::array<bool,2> m_ready{false,false};
  QString m_current, m_next;
  int m_shown = -1, m_requested = 0;
};
}
