// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QWidget>
class QToolButton;
class QHBoxLayout;
// Back/Forward/Up/Home buttons plus the view toggles. Presentation only: it
// owns no history or filesystem state; the dialog sets enablement and handles
// the signals through its navigate() path.
class ChooserNavBar final : public QWidget {
    Q_OBJECT
public:
    explicit ChooserNavBar(QWidget *parent = nullptr);
    void setState(bool canBack, bool canForward, bool canUp);
    // Inserts the location field between the nav buttons and the toggles.
    void setLocationField(QWidget *field);
    QToolButton *back() const { return m_back; }
    QToolButton *forward() const { return m_forward; }
    QToolButton *up() const { return m_up; }
    QToolButton *home() const { return m_home; }
    QToolButton *hidden() const { return m_hidden; }
    QToolButton *preview() const { return m_preview; }
    QToolButton *newFolder() const { return m_newFolder; }
private:
    QToolButton *button(const QString &object, const QString &icon, const QString &fallbackText, const QString &tip, bool checkable = false);
    QHBoxLayout *m_layout;
    QToolButton *m_back, *m_forward, *m_up, *m_home, *m_hidden, *m_preview, *m_newFolder;
};
