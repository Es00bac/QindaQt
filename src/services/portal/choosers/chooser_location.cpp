// SPDX-License-Identifier: GPL-3.0-or-later
#include "chooser_location.h"
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QFileSystemModel>
namespace ChooserLocation {
namespace {
// QCompleter that treats a leading "~" as the home folder when splitting what
// the user typed; completions themselves are the model's absolute paths.
class TildeCompleter final : public QCompleter {
public:
    using QCompleter::QCompleter;
    QStringList splitPath(const QString &path) const override {
        // Keep a trailing slash: it tells QCompleter to list that folder.
        if (path == QLatin1String("~") || path.startsWith(QLatin1String("~/")))
            return QCompleter::splitPath(QDir::homePath() + path.mid(1));
        return QCompleter::splitPath(path);
    }
};
}
QString resolve(const QString &typed, const QString &folder, const QString &home) {
    auto text = typed.trimmed();
    if (text.isEmpty() || text.contains(QChar::Null)) return {};
    if (text == QLatin1String("~")) text = home;
    else if (text.startsWith(QLatin1String("~/"))) text = QDir(home).filePath(text.mid(2));
    return QDir::cleanPath(QDir::isAbsolutePath(text) ? text : QDir(folder).filePath(text));
}
QString validateFolderName(const QString &name) {
    const auto tr = [](const char *s) { return QCoreApplication::translate("ChooserLocation", s); };
    if (name.trimmed().isEmpty()) return tr("Enter a folder name.");
    if (name.contains(QLatin1Char('/')) || name.contains(QChar::Null)) return tr("A folder name cannot contain \"/\".");
    if (name == QLatin1String(".") || name == QLatin1String("..")) return tr("That is not a valid folder name.");
    if (name.toUtf8().size() > 255) return tr("That folder name is too long.");
    return {};
}
QString createFolder(const QString &parent, const QString &name, QString *created) {
    created->clear();
    if (const auto problem = validateFolderName(name); !problem.isEmpty()) return problem;
    const QDir dir(parent);
    if (!QFileInfo(parent).isDir()) return QCoreApplication::translate("ChooserLocation", "The current folder is not available.");
    if (QFileInfo::exists(dir.filePath(name)) || QFileInfo(dir.filePath(name)).isSymLink())
        return QCoreApplication::translate("ChooserLocation", "\"%1\" already exists.").arg(name);
    if (!dir.mkdir(name)) return QCoreApplication::translate("ChooserLocation", "Could not create \"%1\" (permission denied?).").arg(name);
    *created = dir.filePath(name);
    return {};
}
QCompleter *makeDirectoryCompleter(QObject *parent) {
    auto *model = new QFileSystemModel(parent);
    model->setFilter(QDir::Dirs | QDir::NoDotAndDotDot); model->setRootPath(QStringLiteral("/"));
    auto *completer = new TildeCompleter(model, parent);
    completer->setCaseSensitivity(Qt::CaseSensitive); completer->setCompletionMode(QCompleter::PopupCompletion);
    return completer;
}
}
