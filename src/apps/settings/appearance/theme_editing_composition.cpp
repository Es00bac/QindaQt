// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qindaqt/apps/settings_appearance/theme_editing_composition.h>
#include <qindaqt/apps/settings_appearance/theme_workbench.h>
#include <qindaqt/apps/settings_appearance/appearance_settings_model.h>
#include <qindaqt/themes/live_theme_catalog.h>
#include <QDir>
#include <QStandardPaths>
namespace QindaQt::Apps::SettingsAppearance {
class ThemeEditingComposition::Private {
public:
  Private(QStringList roots, QString personal) : catalog(roots), editor(roots, personal) {}
  Themes::LiveThemeCatalog catalog;
  ThemeWorkbench editor;
};
ThemeEditingComposition::ThemeEditingComposition(QStringList roots, AppearanceSettingsModel &model,
    QString personalDirectory, QObject *parent) : QObject(parent) {
  if (personalDirectory.isEmpty()) {
    const auto data = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    if (!data.isEmpty()) personalDirectory = QDir(data).filePath(QStringLiteral("qindaqt/themes"));
  }
  if (!personalDirectory.isEmpty() && !roots.contains(personalDirectory)) roots.append(personalDirectory);
  d = std::make_unique<Private>(roots, personalDirectory);
  connect(&d->catalog, &Themes::LiveThemeCatalog::changed, this, [this, &model] {
    model.setInstalledThemes(d->catalog.themes());
  });
  connect(&d->editor, &ThemeWorkbench::saved, this, [this, &model](const QString &id) {
    if (d->catalog.reload()) model.selectTheme(id);
  });
}
ThemeEditingComposition::~ThemeEditingComposition() = default;
QObject *ThemeEditingComposition::workbench() const { return &d->editor; }
}
