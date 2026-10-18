// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <qindaqt/session/desktop_controls/screensaver_catalog.h>
#include <functional>
namespace QindaQt::Session::DesktopControls {
using ScreensaverFileTrust = std::function<bool(const QString &)>;
// Native lock scenes are executable package code. Every canonical file and
// parent must be root-owned and not group/other writable. Explicit fixture
// catalogs inject their own verifier; the production greeter never does.
bool rootManagedScreensaverFile(const QString &path);
std::optional<ScreensaverCatalogEntry> loadScreensaverManifest(
    const QString &path, const ScreensaverFileTrust &trusted = rootManagedScreensaverFile);
QList<ScreensaverCatalogEntry> discoverScreensaverManifests(
    const QStringList &roots, const ScreensaverFileTrust &trusted = rootManagedScreensaverFile);
QStringList systemScreensaverManifestDirectories();
}
