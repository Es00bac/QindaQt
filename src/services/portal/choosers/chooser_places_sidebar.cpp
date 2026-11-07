// SPDX-License-Identifier: GPL-3.0-or-later
#include "chooser_places_sidebar.h"
#include <QIcon>
ChooserPlacesSidebar::ChooserPlacesSidebar(QList<ChooserPlace> places, QWidget *parent) : QListWidget(parent) {
    setObjectName(QStringLiteral("portalPlaces")); setAccessibleName(tr("Places"));
    setMinimumWidth(140); setMaximumWidth(260); setSelectionMode(SingleSelection); setUniformItemSizes(false);
    bool bookmarkHeader = false;
    for (const auto &place : places) {
        if (place.kind != ChooserPlace::Kind::Standard && !bookmarkHeader) {
            bookmarkHeader = true;
            auto *header = new QListWidgetItem(tr("Bookmarks"), this);
            header->setFlags(Qt::NoItemFlags); header->setData(Qt::UserRole + 1, true);
            QFont font = header->font(); font.setBold(true); header->setFont(font);
        }
        auto *item = new QListWidgetItem(QIcon::fromTheme(place.iconName, QIcon::fromTheme(QStringLiteral("folder"))), place.label, this);
        item->setData(Qt::UserRole, place.path); item->setToolTip(place.path);
    }
    connect(this, &QListWidget::itemClicked, this, &ChooserPlacesSidebar::request);
    connect(this, &QListWidget::itemActivated, this, &ChooserPlacesSidebar::request);
}
void ChooserPlacesSidebar::request(QListWidgetItem *item) {
    const auto path = item ? item->data(Qt::UserRole).toString() : QString{};
    if (!path.isEmpty()) Q_EMIT placeRequested(path);
}
void ChooserPlacesSidebar::setCurrent(const QString &folder) {
    const QSignalBlocker blocker(this);
    clearSelection(); setCurrentItem(nullptr);
    for (int row = 0; row < count(); ++row)
        if (item(row)->data(Qt::UserRole).toString() == folder) { setCurrentRow(row); return; }
}
