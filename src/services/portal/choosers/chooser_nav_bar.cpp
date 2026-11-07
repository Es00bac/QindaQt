// SPDX-License-Identifier: GPL-3.0-or-later
#include "chooser_nav_bar.h"
#include <QHBoxLayout>
#include <QIcon>
#include <QToolButton>
ChooserNavBar::ChooserNavBar(QWidget *parent) : QWidget(parent), m_layout(new QHBoxLayout(this)) {
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_back = button(QStringLiteral("portalBack"), QStringLiteral("go-previous"), tr("Back"), tr("Back (Alt+Left)"));
    m_forward = button(QStringLiteral("portalForward"), QStringLiteral("go-next"), tr("Forward"), tr("Forward (Alt+Right)"));
    m_up = button(QStringLiteral("portalUp"), QStringLiteral("go-up"), tr("Up"), tr("Parent folder (Alt+Up)"));
    m_home = button(QStringLiteral("portalHome"), QStringLiteral("go-home"), tr("Home"), tr("Home folder (Alt+Home)"));
    m_hidden = button(QStringLiteral("portalShowHidden"), QStringLiteral("view-visible"), tr("Hidden"), tr("Show hidden files (Ctrl+H)"), true);
    m_preview = button(QStringLiteral("portalShowPreview"), QStringLiteral("view-preview"), tr("Preview"), tr("Show preview pane (Ctrl+P)"), true);
    m_newFolder = button(QStringLiteral("portalNewFolder"), QStringLiteral("folder-new"), tr("New folder"), tr("Create a new folder here (Ctrl+Shift+N)"));
    m_newFolder->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    for (auto *b : {m_back, m_forward, m_up, m_home}) m_layout->addWidget(b);
    for (auto *b : {m_hidden, m_preview, m_newFolder}) m_layout->addWidget(b);
}
QToolButton *ChooserNavBar::button(const QString &object, const QString &icon, const QString &fallbackText, const QString &tip, bool checkable) {
    auto *b = new QToolButton(this); b->setObjectName(object); b->setAutoRaise(true); b->setCheckable(checkable);
    b->setIcon(QIcon::fromTheme(icon)); b->setToolTip(tip); b->setAccessibleName(fallbackText);
    // Themes without the icon would leave an empty button; fall back to text.
    if (b->icon().isNull()) { b->setText(fallbackText); b->setToolButtonStyle(Qt::ToolButtonTextOnly); }
    return b;
}
void ChooserNavBar::setState(bool canBack, bool canForward, bool canUp) {
    m_back->setEnabled(canBack); m_forward->setEnabled(canForward); m_up->setEnabled(canUp);
}
void ChooserNavBar::setLocationField(QWidget *field) { m_layout->insertWidget(4, field, 1); }
