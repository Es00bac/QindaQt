// SPDX-License-Identifier: GPL-3.0-or-later
#include "file_chooser_dialog.h"
#include "chooser_location.h"
#include "chooser_places.h"
#include "chooser_nav_bar.h"
#include "chooser_places_sidebar.h"
#include "chooser_preview_pane.h"
#include "choice_controls.h"
#include "media_presenter.h"
#include "media_sidebar.h"
#include <QColor>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QScreen>
#include <QShortcut>
#include <QSplitter>
#include <QToolButton>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileSystemModel>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSet>
#include <QHeaderView>
#include <QTreeView>
#include <QUrl>
#include <QVBoxLayout>
using namespace QindaQt::Services::Portal;
FileChooserDialog::FileChooserDialog(FileChooserRequest request, QindaQt::RemovableMedia::MediaSource *mediaSource)
    : ChooserDialog(request.question), m_request(std::move(request)), m_files(new QFileSystemModel(this)),
      m_proxy(new FileFilterProxy(this)), m_view(new QTreeView(this)), m_folder(new QLineEdit(this)),
      m_name(new QLineEdit(this)), m_filters(new QComboBox(this)), m_choices(new ChoiceControls(m_request.question.choices, this)) {
    auto *layout = new QVBoxLayout(this);
    m_nav = new ChooserNavBar(this); m_nav->setLocationField(m_folder); layout->addWidget(m_nav);
    m_locationError = new QLabel(this); m_locationError->setObjectName(QStringLiteral("portalLocationError"));
    m_locationError->setTextFormat(Qt::PlainText); m_locationError->setWordWrap(true); m_locationError->hide();
    { auto palette = m_locationError->palette(); palette.setColor(QPalette::WindowText, QColor(0xc0, 0x39, 0x2b)); m_locationError->setPalette(palette); }
    layout->addWidget(m_locationError);
    m_folder->setClearButtonEnabled(true); m_folder->setPlaceholderText(tr("Type a path or ~/folder and press Enter"));
    m_folder->setCompleter(ChooserLocation::makeDirectoryCompleter(m_folder));
    m_folder->setObjectName(QStringLiteral("portalFolder")); m_folder->setAccessibleName(tr("Folder"));
    m_files->setFilter(QDir::AllEntries | QDir::NoDotAndDotDot); m_files->setReadOnly(true);
    m_proxy->setSourceModel(m_files); m_view->setModel(m_proxy);
    m_view->setObjectName(QStringLiteral("portalFiles")); m_view->setAccessibleName(tr("Files and folders"));
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(m_request.multiple ? QAbstractItemView::ExtendedSelection : QAbstractItemView::SingleSelection);
    m_view->setRootIsDecorated(false); m_view->setSortingEnabled(true); m_view->sortByColumn(0, Qt::AscendingOrder);
    auto *split = new QSplitter(Qt::Horizontal, this); split->setObjectName(QStringLiteral("portalSplitter"));
    auto *side = new QWidget(split); auto *sideLayout = new QVBoxLayout(side); sideLayout->setContentsMargins(0, 0, 0, 0);
    m_places = new ChooserPlacesSidebar(ChooserPlaces::build(ChooserPlaces::defaultFileManagerStateDirectory(), ChooserPlaces::defaultGtkBookmarksFile()), side);
    sideLayout->addWidget(m_places, 1);
    if (mediaSource) {
        m_media = new ChooserMediaPresenter(*mediaSource, m_request.mode != FileChooserMode::Open, this);
        sideLayout->addWidget(new ChooserMediaSidebar(*m_media, side));
        connect(m_media, &ChooserMediaPresenter::navigateRequested, this, [this](const QString &root) { m_name->clear(); navigate(root); });
        connect(m_media, &ChooserMediaPresenter::locationInvalidated, this, [this] {
            ++m_selectionGeneration;
            m_view->selectionModel()->clearSelection(); m_name->clear(); m_view->setEnabled(false); updateMediaRestriction();
        });
        connect(m_media, &ChooserMediaPresenter::changed, this, &FileChooserDialog::updateMediaRestriction);
        connect(this, &QDialog::finished, m_media, &ChooserMediaPresenter::closeInterest);
    }
    split->addWidget(side); split->addWidget(m_view);
    m_preview = new ChooserPreviewPane(split); split->addWidget(m_preview);
    split->setStretchFactor(0, 0); split->setStretchFactor(1, 1); split->setStretchFactor(2, 0);
    split->setChildrenCollapsible(false); split->setSizes({190, 520, 200});
    layout->addWidget(split, 1);
    m_view->setAllColumnsShowFocus(true); m_view->header()->setStretchLastSection(false); m_view->setColumnWidth(0, 300);
    m_mediaRestriction = new QLabel(this); m_mediaRestriction->setObjectName(QStringLiteral("portalMediaRestriction"));
    m_mediaRestriction->setTextFormat(Qt::PlainText); m_mediaRestriction->setWordWrap(true); layout->addWidget(m_mediaRestriction);
    m_name->setObjectName(QStringLiteral("portalFilename")); m_name->setAccessibleName(tr("File name"));
    layout->addWidget(new QLabel(tr("File name"), this)); layout->addWidget(m_name);
    m_name->setVisible(!m_request.directory); m_name->setText(m_request.currentName);
    connect(m_name, &QLineEdit::textChanged, this, [this] { ++m_selectionGeneration; });
    m_filters->setObjectName(QStringLiteral("portalFilter")); m_filters->setAccessibleName(tr("File type"));
    for (const auto &filter : m_request.filters) m_filters->addItem(filter.label);
    m_filters->setCurrentIndex(m_request.currentFilter); m_filters->setVisible(!m_request.filters.isEmpty());
    layout->addWidget(m_filters); layout->addWidget(m_choices);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    m_accept = buttons->button(QDialogButtonBox::Ok);
    buttons->button(QDialogButtonBox::Ok)->setText(m_request.question.grantLabel);
    buttons->button(QDialogButtonBox::Ok)->setObjectName(QStringLiteral("portalChooserAccept"));
    buttons->button(QDialogButtonBox::Cancel)->setObjectName(QStringLiteral("portalChooserCancel"));
    layout->addWidget(buttons); connect(buttons, &QDialogButtonBox::accepted, this, &FileChooserDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_folder, &QLineEdit::returnPressed, this, &FileChooserDialog::openLocation);
    connect(m_folder, &QLineEdit::textEdited, this, [this] { showLocationError({}); });
    connect(m_places, &ChooserPlacesSidebar::placeRequested, this, [this](const QString &path) { m_name->clear(); navigate(path); });
    connect(m_nav->back(), &QToolButton::clicked, this, [this] {
        const auto target = m_history.back();
        if (!target.isEmpty() && !navigate(target, false)) { m_history.forget(target); updateNavigationState(); }
    });
    connect(m_nav->forward(), &QToolButton::clicked, this, [this] {
        const auto target = m_history.forward();
        if (!target.isEmpty() && !navigate(target, false)) { m_history.forget(target); updateNavigationState(); }
    });
    connect(m_nav->up(), &QToolButton::clicked, this, [this] { if (m_currentFolder != QLatin1String("/")) navigate(QFileInfo(m_currentFolder).dir().absolutePath()); });
    connect(m_nav->home(), &QToolButton::clicked, this, [this] { navigate(QDir::homePath()); });
    connect(m_nav->hidden(), &QToolButton::toggled, this, &FileChooserDialog::setShowHidden);
    connect(m_nav->preview(), &QToolButton::toggled, this, [this](bool on) { m_preview->setVisible(on); if (on) updatePreview(); else m_preview->clear(); });
    connect(m_nav->newFolder(), &QToolButton::clicked, this, &FileChooserDialog::promptNewFolder);
    connect(m_files, &QFileSystemModel::directoryLoaded, this, &FileChooserDialog::trySelectPending);
    connect(m_files, &QAbstractItemModel::rowsInserted, this, &FileChooserDialog::trySelectPending);
    const auto shortcut = [this](const QKeySequence &keys, QWidget *scope, auto &&action) {
        auto *s = new QShortcut(keys, scope); s->setContext(scope == this ? Qt::WindowShortcut : Qt::WidgetShortcut);
        connect(s, &QShortcut::activated, this, action);
    };
    shortcut(QKeySequence(Qt::ALT | Qt::Key_Left), this, [this] { m_nav->back()->click(); });
    shortcut(QKeySequence(Qt::ALT | Qt::Key_Right), this, [this] { m_nav->forward()->click(); });
    shortcut(QKeySequence(Qt::ALT | Qt::Key_Up), this, [this] { m_nav->up()->click(); });
    shortcut(QKeySequence(Qt::ALT | Qt::Key_Home), this, [this] { m_nav->home()->click(); });
    shortcut(QKeySequence(Qt::Key_Backspace), m_view, [this] { m_nav->up()->click(); });
    shortcut(QKeySequence(Qt::CTRL | Qt::Key_L), this, [this] { m_folder->setFocus(); m_folder->selectAll(); });
    shortcut(QKeySequence(Qt::CTRL | Qt::Key_H), this, [this] { m_nav->hidden()->toggle(); });
    shortcut(QKeySequence(Qt::CTRL | Qt::Key_P), this, [this] { m_nav->preview()->toggle(); });
    shortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_N), this, [this] { if (m_nav->newFolder()->isVisibleTo(this)) m_nav->newFolder()->click(); });
    // Enter on a selected folder opens it; otherwise it behaves like OK.
    const auto enter = [this] {
        const auto selected = m_view->selectionModel()->selectedRows();
        if (selected.size() == 1) { const auto info = m_files->fileInfo(m_proxy->mapToSource(selected.first())); if (info.isDir()) { navigate(info.filePath()); return; } }
        accept();
    };
    shortcut(QKeySequence(Qt::Key_Return), m_view, enter); shortcut(QKeySequence(Qt::Key_Enter), m_view, enter);
    m_nav->newFolder()->setVisible(m_request.mode != FileChooserMode::Open || m_request.directory);
    m_nav->preview()->setChecked(m_request.mode == FileChooserMode::Open); m_preview->setVisible(m_nav->preview()->isChecked());
    QSize wanted(900, 600);
    if (const auto *screen = QGuiApplication::primaryScreen()) wanted = wanted.boundedTo(screen->availableGeometry().size() * 9 / 10);
    resize(wanted);
    connect(m_view, &QTreeView::doubleClicked, this, [this](const QModelIndex &index) {
        const auto info = m_files->fileInfo(m_proxy->mapToSource(index));
        if (info.isDir()) navigate(info.filePath()); else if (!m_request.directory) { m_name->setText(info.fileName()); accept(); }
    });
    connect(m_view->selectionModel(), &QItemSelectionModel::selectionChanged, this, [this] {
        ++m_selectionGeneration;
        m_name->clear();
        const auto selected = m_view->selectionModel()->selectedRows();
        if (selected.size() == 1) { const auto info = m_files->fileInfo(m_proxy->mapToSource(selected.first())); if (info.isFile()) m_name->setText(info.fileName()); }
        updatePreview();
    });
    connect(m_filters, &QComboBox::currentIndexChanged, this, [this](int index) {
        m_proxy->select(index >= 0 ? m_request.filters.value(index) : FileFilter{}, m_request.directory);
    });
    m_proxy->select(m_request.currentFilter >= 0 ? m_request.filters.value(m_request.currentFilter) : FileFilter{}, m_request.directory);
    QString folder = m_request.folder;
    if (!m_request.currentFile.isEmpty()) { const QFileInfo info(m_request.currentFile); folder = info.absolutePath(); m_name->setText(info.fileName()); }
    if (folder.isEmpty() || !QFileInfo(folder).isDir()) folder = QDir::homePath();
    navigate(folder);
}
bool FileChooserDialog::navigate(const QString &folder, bool recordHistory) {
    const QFileInfo info(folder); const auto canonical = info.canonicalFilePath();
    if (!info.isDir() || canonical.isEmpty()) return false;
    ++m_selectionGeneration; m_pendingSelect.clear();
    m_currentFolder = canonical; m_folder->setText(canonical); showLocationError({});
    m_view->selectionModel()->clearSelection();
    m_view->setRootIndex(m_proxy->mapFromSource(m_files->setRootPath(canonical)));
    m_view->setEnabled(true);
    if (m_media) m_media->setLocation(canonical);
    if (recordHistory) m_history.visit(canonical);
    m_places->setCurrent(canonical); m_preview->clear(); updateNavigationState();
    updateMediaRestriction();
    return true;
}
void FileChooserDialog::updateNavigationState() {
    m_nav->setState(m_history.canGoBack(), m_history.canGoForward(), !m_currentFolder.isEmpty() && m_currentFolder != QLatin1String("/"));
}
void FileChooserDialog::showLocationError(const QString &message) {
    m_locationError->setText(message); m_locationError->setVisible(!message.isEmpty());
}
void FileChooserDialog::openLocation() {
    const auto path = ChooserLocation::resolve(m_folder->text(), m_currentFolder, QDir::homePath());
    if (path.isEmpty()) { showLocationError(tr("Enter a folder or file path.")); return; }
    const QFileInfo info(path);
    if (info.isDir()) { m_name->clear(); if (!navigate(path)) showLocationError(tr("Cannot open the folder \"%1\".").arg(path)); return; }
    const bool wantsFile = !m_request.directory;
    if (wantsFile && info.isFile() && navigate(info.absolutePath())) { m_name->setText(info.fileName()); selectWhenListed(info.absoluteFilePath()); return; }
    // Save: a new file name in an existing folder fills the name field.
    if (wantsFile && m_request.mode != FileChooserMode::Open && !info.exists() && !info.isSymLink() && QFileInfo(info.absolutePath()).isDir()
        && navigate(info.absolutePath())) { m_name->setText(info.fileName()); return; }
    if (!info.exists()) showLocationError(tr("\"%1\" does not exist.").arg(path));
    else showLocationError(m_request.directory ? tr("\"%1\" is not a folder.").arg(path) : tr("\"%1\" cannot be opened here.").arg(path));
}
void FileChooserDialog::setShowHidden(bool show) {
    m_files->setFilter(QDir::AllEntries | QDir::NoDotAndDotDot | (show ? QDir::Hidden : QDir::Filters{}));
}
void FileChooserDialog::selectWhenListed(const QString &path) { m_pendingSelect = path; trySelectPending(); }
void FileChooserDialog::trySelectPending() {
    if (m_pendingSelect.isEmpty()) return;
    const auto index = m_proxy->mapFromSource(m_files->index(m_pendingSelect));
    if (!index.isValid()) return;
    m_pendingSelect.clear();
    m_view->selectionModel()->select(index, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    m_view->scrollTo(index);
}
void FileChooserDialog::updatePreview() {
    const auto selected = m_view->selectionModel()->selectedRows();
    // AGENT-GUARD: no preview for a location the media presenter has
    // withdrawn or restricted, so a removed/locked device is never read.
    if (!m_nav->preview()->isChecked() || selected.size() != 1 || !m_view->isEnabled() || (m_media && !m_media->canAccept())) { m_preview->clear(); return; }
    const auto info = m_files->fileInfo(m_proxy->mapToSource(selected.first()));
    if (info.isFile() && !info.isSymLink()) m_preview->showFile(info.absoluteFilePath()); else m_preview->clear();
}
void FileChooserDialog::promptNewFolder() {
    bool ok = false;
    const auto name = QInputDialog::getText(this, tr("New folder"), tr("Folder name"), QLineEdit::Normal, QString{}, &ok);
    if (ok) createFolderNamed(name.trimmed());
}
bool FileChooserDialog::createFolderNamed(const QString &name) {
    // The prompt may have run a nested event loop: revoke any captured selection.
    ++m_selectionGeneration;
    if (m_media && !m_media->canAccept()) return false;
    QString created; const auto problem = ChooserLocation::createFolder(m_currentFolder, name, &created);
    if (!problem.isEmpty()) { showLocationError(problem); return false; }
    showLocationError({}); selectWhenListed(created);
    return true;
}
void FileChooserDialog::updateMediaRestriction() {
    if (m_accept) m_accept->setEnabled(!m_media || m_media->canAccept());
    if (m_mediaRestriction) {
        m_mediaRestriction->setText(m_media ? m_media->restriction() : QString{});
        m_mediaRestriction->setVisible(!m_mediaRestriction->text().isEmpty());
    }
}
QStringList FileChooserDialog::selections() const {
    QStringList paths;
    if (m_request.mode == FileChooserMode::Save || (!m_request.directory && !m_name->text().isEmpty()
        && (!m_request.multiple || m_view->selectionModel()->selectedRows().size() <= 1))) {
        const auto name = m_name->text();
        if (name.isEmpty() || name.contains('/') || name.contains(QChar::Null) || name == QStringLiteral(".") || name == QStringLiteral("..")) return {};
        paths.append(QDir(m_currentFolder).filePath(name));
    } else {
        for (const auto &index : m_view->selectionModel()->selectedRows()) paths.append(m_files->filePath(m_proxy->mapToSource(index)));
        if (paths.isEmpty() && m_request.directory) paths.append(m_currentFolder);
    }
    return paths;
}
QStringList FileChooserDialog::saveMany(const QString &folder) const {
    QStringList paths; QSet<QString> reserved;
    for (const auto &name : m_request.files) {
        QString path = QDir(folder).filePath(name);
        // No file is opened/truncated here. Collision-free suggested names
        // avoid implicit overwrite; the eventual writer still owns its race.
        for (int suffix = 1; QFileInfo::exists(path) || QFileInfo(path).isSymbolicLink() || reserved.contains(path); ++suffix) {
            if (suffix > 1000) return {};
            path = QDir(folder).filePath(name + QStringLiteral(" (%1)").arg(suffix));
        }
        reserved.insert(path); paths.append(path);
    }
    return paths;
}
void FileChooserDialog::accept() {
    if (m_media && !m_media->canAccept()) return;
    const auto generation = m_selectionGeneration;
    const auto currentSelection = [this, generation] { return generation == m_selectionGeneration && (!m_media || m_media->canAccept()); };
    auto paths = selections();
    if (paths.isEmpty() || paths.size() > 128 || (!m_request.multiple && paths.size() != 1)) return;
    if (m_request.mode == FileChooserMode::SaveMany) {
        const QFileInfo folder(paths.first()); if (!folder.isDir()) return;
        paths = saveMany(folder.canonicalFilePath()); if (paths.size() != m_request.files.size()) return;
    }
    QJsonArray uris;
    for (const auto &path : paths) {
        const QFileInfo info(path); QString normalized;
        if (m_request.mode == FileChooserMode::Open) {
            if (!info.exists() || (m_request.directory ? !info.isDir() : !info.isFile())) return;
            normalized = info.canonicalFilePath();
        } else {
            if (info.exists() || info.isSymbolicLink()) {
                if (!info.isFile()) return;
                if (QMessageBox::question(this, tr("Replace existing file?"), tr("A file with this name already exists. Replace it?"),
                    QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
                // AGENT-GUARD: the overwrite prompt spins a nested event loop.
                // Owner/attachment/read-only changes and explicit navigation
                // can revoke the captured selection while it is open.
                if (!currentSelection()) return;
                normalized = info.canonicalFilePath();
            } else {
                const QFileInfo parent(info.absolutePath()); if (!parent.isDir()) return;
                normalized = QDir(parent.canonicalFilePath()).filePath(info.fileName());
            }
        }
        if (normalized.isEmpty()) return;
        uris.append(QUrl::fromLocalFile(normalized).toString(QUrl::FullyEncoded));
    }
    const QJsonObject result{{"uris", uris}, {"choices", m_choices->values()}, {"filter", m_filters->currentIndex()}};
    if (currentSelection() && fileChooserResults(m_request, result)) succeed(result);
}
