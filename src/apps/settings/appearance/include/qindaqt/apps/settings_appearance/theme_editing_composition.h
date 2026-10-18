// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <QObject>
#include <QStringList>
#include <memory>
namespace QindaQt::Apps::SettingsAppearance {
class AppearanceSettingsModel;
// GUI-thread file-definition composition. Borrows the route model; owns its
// catalog/watchers/workbench. QML roots must retire before destruction. Saving
// a copy refreshes validated definitions and selects a draft, never Apply.
class ThemeEditingComposition final : public QObject {
  Q_OBJECT
public:
  ThemeEditingComposition(QStringList roots, AppearanceSettingsModel &model,
                          QString personalDirectory = {}, QObject *parent = nullptr);
  ~ThemeEditingComposition() override;
  QObject *workbench() const;
private:
  class Private;
  std::unique_ptr<Private> d;
};
}
