// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QObject>
#include <QString>
namespace QindaQt::LockGreeter {
// The one credential entry every output's greeter shows and edits.
//
// AGENT-CONTRACT: Main.qml mirrors its password field into `text` and back, so
// keystrokes reach one entry no matter which output's surface holds keyboard
// focus. With per-output fields, any focus change mid-typing (pointer moved to
// another monitor, or the compositor's focus ping-pong of 2026-11-07) split the
// password across greeters and made unlocking with two displays impossible.
// Owned by NativeWindows; lives on the GUI thread and outlives every view.
// Clearing stays the controller's job (clearFields -> each field clears -> here).
class CredentialDraft final : public QObject {
  Q_OBJECT
  Q_PROPERTY(QString text READ text WRITE setText NOTIFY textChanged)
public:
  using QObject::QObject;
  QString text() const { return m_text; }
  void setText(const QString &text) {
    if (text == m_text) return;
    m_text = text;
    Q_EMIT textChanged();
  }
Q_SIGNALS:
  void textChanged();
private:
  QString m_text;
};
} // namespace QindaQt::LockGreeter
