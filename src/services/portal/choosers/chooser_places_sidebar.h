// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "chooser_places.h"
#include <QListWidget>
// Single-click places list. Presentation only: it reports a clicked path and
// the dialog routes it through navigate(), which canonicalizes and applies
// media policy. Rows come from ChooserPlaces::build().
class ChooserPlacesSidebar final : public QListWidget {
    Q_OBJECT
public:
    explicit ChooserPlacesSidebar(QList<ChooserPlace> places, QWidget *parent = nullptr);
    // Highlights the row whose path equals `folder` (no signal), else clears.
    void setCurrent(const QString &folder);
Q_SIGNALS:
    void placeRequested(const QString &path);
private:
    void request(QListWidgetItem *);
};
