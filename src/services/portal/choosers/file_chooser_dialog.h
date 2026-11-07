// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "chooser_dialog.h"
#include "chooser_history.h"
#include "file_filter_proxy.h"
class QFileSystemModel;
class QTreeView;
class QLineEdit;
class QComboBox;
class ChoiceControls;
class ChooserMediaPresenter;
class QLabel;
class QPushButton;
class ChooserNavBar;
class ChooserPlacesSidebar;
class ChooserPreviewPane;
namespace QindaQt::RemovableMedia { class MediaSource; }
class FileChooserDialog final : public ChooserDialog {
    Q_OBJECT
public:
    explicit FileChooserDialog(QindaQt::Services::Portal::FileChooserRequest,
        QindaQt::RemovableMedia::MediaSource *mediaSource = nullptr);
public Q_SLOTS:
    void accept() override;
    // Creates a folder in the current folder and selects it. Public so the
    // New folder prompt and tests share one validated path; returns whether
    // it was created (the error, if any, is shown inline).
    bool createFolderNamed(const QString &name);
private:
    // AGENT-GUARD: the only way the shown folder changes. It canonicalizes,
    // bumps the selection generation and informs the media presenter, so every
    // caller (typed path, places, history, Up, media) keeps those invariants.
    // History moves pass recordHistory=false. Returns false for a non-directory.
    bool navigate(const QString &, bool recordHistory = true);
    void openLocation();
    void showLocationError(const QString &);
    void updateNavigationState();
    void updatePreview();
    void setShowHidden(bool);
    void selectWhenListed(const QString &);
    void trySelectPending();
    void promptNewFolder();
    void updateMediaRestriction();
    QStringList selections() const;
    QStringList saveMany(const QString &) const;
    QindaQt::Services::Portal::FileChooserRequest m_request;
    QFileSystemModel *m_files;
    FileFilterProxy *m_proxy;
    QTreeView *m_view;
    QLineEdit *m_folder, *m_name;
    QComboBox *m_filters;
    ChoiceControls *m_choices;
    QString m_currentFolder;
    quint64 m_selectionGeneration = 0;
    ChooserMediaPresenter *m_media = nullptr;
    QLabel *m_mediaRestriction = nullptr;
    QPushButton *m_accept = nullptr;
    ChooserHistory m_history;
    ChooserNavBar *m_nav = nullptr;
    ChooserPlacesSidebar *m_places = nullptr;
    ChooserPreviewPane *m_preview = nullptr;
    QLabel *m_locationError = nullptr;
    QString m_pendingSelect;
};
