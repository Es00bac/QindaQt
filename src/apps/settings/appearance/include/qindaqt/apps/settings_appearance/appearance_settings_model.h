// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include "qindaqt/apps/settings_appearance/appearance_preview.h"
#include "qindaqt/apps/settings_appearance/user_wallpaper_catalog.h"
#include "qindaqt/apps/settings_appearance/appearance_values.h"

#include "qindaqt/design_tokens/token_facade.h"
#include "qindaqt/themes/decoration_theme_spec.h"

#include <QColor>
#include <QFont>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QUrl>
#include <QVariantMap>
#include <QVector>

namespace QindaQt::Services::SettingsClient {
class SettingsClient;
struct CommitOutcome;
}

namespace QindaQt::Apps::SettingsAppearance {

class WallpaperTargetCatalog;

// AGENT-CONTRACT: Projection of one SettingsClient scoped to
// AppearanceKeys::scopedKeys(). The rules follow the accepted Settings1
// controller contract (wiki/architecture/settings-service.md): last confirmed
// values are never claimed to be current authority during loss; owner loss
// forbids writes; an uncertain write is never replayed automatically; a
// conflict is private until a fresh baseline lands and then requires explicit
// user intent. QML must consume this model, never the raw settings client.
//
// Because the public client only commits one key per transaction, applyDraft()
// writes changed keys one at a time in AppearanceKeys::scopedKeys() order and
// reports truthful per-key outcomes; it never claims one atomic transaction.
class AppearanceSettingsModel final : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool loading READ loading NOTIFY stateChanged)
    Q_PROPERTY(bool ready READ ready NOTIFY stateChanged)
    Q_PROPERTY(bool saving READ saving NOTIFY stateChanged)
    Q_PROPERTY(bool conflict READ conflict NOTIFY stateChanged)
    Q_PROPERTY(bool unavailable READ unavailable NOTIFY stateChanged)
    Q_PROPERTY(bool hasConfirmed READ hasConfirmed NOTIFY stateChanged)
    Q_PROPERTY(bool canEdit READ canEdit NOTIFY stateChanged)
    Q_PROPERTY(bool draftDirty READ draftDirty NOTIFY draftChanged)
    Q_PROPERTY(bool draftValid READ draftValid NOTIFY draftChanged)
    Q_PROPERTY(bool applyAvailable READ applyAvailable NOTIFY stateChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY stateChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY stateChanged)
    Q_PROPERTY(QVariantList saveResults READ saveResults NOTIFY saveResultsChanged)
    Q_PROPERTY(QString saveResultsText READ saveResultsText
                   NOTIFY saveResultsChanged)
    Q_PROPERTY(bool saveResultsHaveFailure READ saveResultsHaveFailure
                   NOTIFY saveResultsChanged)
    Q_PROPERTY(QVariantMap draft READ draft NOTIFY draftChanged)
    Q_PROPERTY(QString confirmedMonospaceFamily READ confirmedMonospaceFamily
                   NOTIFY draftChanged)
    Q_PROPERTY(QVariantMap fieldErrors READ fieldErrors NOTIFY draftChanged)
    Q_PROPERTY(QVariantList installedIconThemes READ installedIconThemes CONSTANT)
    Q_PROPERTY(QVariantList installedThemes READ installedThemes NOTIFY installedThemesChanged)
    Q_PROPERTY(QVariantList bundledWallpapers READ bundledWallpapers CONSTANT)
    Q_PROPERTY(QObject *userWallpaperCatalog READ userWallpaperCatalog CONSTANT)
    Q_PROPERTY(QStringList installedMonospaceFamilies READ installedMonospaceFamilies CONSTANT)
    Q_PROPERTY(QString resolvedThemeId READ resolvedThemeId NOTIFY previewChanged)
    Q_PROPERTY(bool configuredThemeInstalled READ configuredThemeInstalled
                   NOTIFY previewChanged)
    Q_PROPERTY(QString fallbackNotice READ fallbackNotice NOTIFY previewChanged)
    // The palette ordinary Qt6 applications receive for the previewed theme:
    // QST tokens projected through the platform-theme mapping (ADR-0115) as
    // {role, color} entries, so the Themes section can show that the same
    // choice themes both QindaQt surfaces and stock Qt applications.
    Q_PROPERTY(QVariantList previewQtPalette READ previewQtPalette
                   NOTIFY previewChanged)
    // Window-chrome and toolkit projections for the Appearance preview
    // window (ADR-0127): the compositor's flattened decoration chrome, the
    // QPalette roles ordinary Qt applications receive, that palette's font,
    // and the theme canvas the windows sit on.
    Q_PROPERTY(QVariantMap previewChrome READ previewChrome NOTIFY previewChanged)
    Q_PROPERTY(QVariantMap previewToolkitPalette READ previewToolkitPalette
                   NOTIFY previewChanged)
    Q_PROPERTY(QFont previewToolkitFont READ previewToolkitFont NOTIFY previewChanged)
    Q_PROPERTY(QColor previewCanvasColor READ previewCanvasColor NOTIFY previewChanged)
    // Container chrome arrangement and palette for the draft (ADR-0129), in
    // the map shape AppearanceContainerPreview paints.
    Q_PROPERTY(QVariantMap previewContainerStyle READ previewContainerStyle
                   NOTIFY previewChanged)
    // Decoration documents installed beside the themes (ADR-0207): the
    // theme's own pairing first, then every document, each carrying the
    // window chrome and container style it gives the resolved theme under
    // the draft arrangement, so the choosers paint real previews.
    Q_PROPERTY(QVariantList decorationDocuments READ decorationDocuments
                   NOTIFY previewChanged)
    // The draft wallpaper as a file URL the previews paint behind their
    // windows; empty when no wallpaper is chosen or the file is unknown.
    Q_PROPERTY(QUrl previewWallpaper READ previewWallpaper NOTIFY previewChanged)
    // ADR-0286: the displays and desktops a wallpaper can be chosen for (null
    // until composition lends a catalog), the draft's saved per-display and
    // per-desktop choices with their labels, and a notice when the confirmed
    // choices could not be read.
    Q_PROPERTY(QObject *wallpaperTargets READ wallpaperTargets NOTIFY wallpaperTargetsChanged)
    Q_PROPERTY(QVariantList wallpaperAssignmentRows READ wallpaperAssignmentRows
                   NOTIFY wallpaperAssignmentsChanged)
    Q_PROPERTY(QString wallpaperAssignmentsNotice READ wallpaperAssignmentsNotice
                   NOTIFY wallpaperAssignmentsChanged)

public:
    // AGENT-CONTRACT: Construct, call, and destroy this model on the GUI
    // thread. `client` must outlive the model. `previewFacade`, when non-null,
    // must belong to the same thread; it is guarded so facade destruction
    // before the model disables preview publication rather than dangling.
    // The facade may be null in focused model tests because preview
    // publication is never a precondition for truthful settings state.
    // AGENT-NOTE: The client type is spelled out fully because the unqualified
    //-looking `Services::SettingsClient` names the namespace, not the class.
    explicit AppearanceSettingsModel(
        QindaQt::Services::SettingsClient::SettingsClient &client,
        QVector<Themes::ThemeSpec> installedThemes,
        QVariantList bundledWallpapers, Qt::ColorScheme platformScheme,
        DesignTokens::TokenFacade *previewFacade = nullptr,
        QObject *parent = nullptr);

    [[nodiscard]] bool loading() const noexcept;
    [[nodiscard]] bool ready() const noexcept;
    [[nodiscard]] bool saving() const noexcept;
    [[nodiscard]] bool conflict() const noexcept;
    [[nodiscard]] bool unavailable() const noexcept;
    [[nodiscard]] bool hasConfirmed() const noexcept;
    [[nodiscard]] bool canEdit() const noexcept;
    [[nodiscard]] bool draftDirty() const noexcept;
    [[nodiscard]] bool draftValid() const noexcept;
    [[nodiscard]] bool applyAvailable() const;
    [[nodiscard]] QString statusText() const;
    [[nodiscard]] QString errorText() const;
    [[nodiscard]] QVariantList saveResults() const;
    [[nodiscard]] QString saveResultsText() const;
    [[nodiscard]] bool saveResultsHaveFailure() const noexcept;
    [[nodiscard]] QVariantMap draft() const;
    [[nodiscard]] QString confirmedMonospaceFamily() const;
    [[nodiscard]] QVariantMap fieldErrors() const;
    [[nodiscard]] QVariantList installedThemes() const;
    [[nodiscard]] QVariantList installedIconThemes() const;
    [[nodiscard]] QVariantList bundledWallpapers() const;
    [[nodiscard]] QObject *userWallpaperCatalog() { return &m_userWallpaperCatalog; }
    [[nodiscard]] QStringList installedMonospaceFamilies() const;
    [[nodiscard]] QString resolvedThemeId() const;
    [[nodiscard]] bool configuredThemeInstalled() const;
    [[nodiscard]] QString fallbackNotice() const;
    [[nodiscard]] QVariantList previewQtPalette() const;
    [[nodiscard]] QVariantMap previewChrome() const;
    [[nodiscard]] QVariantMap previewToolkitPalette() const;
    [[nodiscard]] QFont previewToolkitFont() const;
    [[nodiscard]] QColor previewCanvasColor() const;
    [[nodiscard]] QVariantMap previewContainerStyle() const;
    [[nodiscard]] QVariantList decorationDocuments() const;
    [[nodiscard]] QUrl previewWallpaper() const;
    [[nodiscard]] QObject *wallpaperTargets() const;
    [[nodiscard]] QVariantList wallpaperAssignmentRows() const;
    [[nodiscard]] QString wallpaperAssignmentsNotice() const;

    // Borrowed and guarded: composition keeps the catalog alive while QML
    // can reach it. Null offers only the everywhere wallpaper.
    void setWallpaperTargets(WallpaperTargetCatalog *targets);

    // Replaces the decoration document catalog. Construction loads the
    // standard directories; tests and focused compositions inject their own.
    // Replaces loader-valid definition data without changing the user's draft
    // or saving preferences. Composition owns catalog watching and diagnostics.
    bool setInstalledThemes(QVector<Themes::ThemeSpec> themes);
    void setDecorationDocuments(QVector<Themes::DecorationThemeSpec> documents);

    // Coerces and stores one draft field. Returns false without changing the
    // draft when the key is unknown or the value does not fit the field type.
    Q_INVOKABLE bool setDraftValue(const QString &key, const QVariant &value);
    // One theme-card choice replaces the theme, its light/dark preference,
    // and every window/container chrome override in the same draft change.
    // Existing advanced edits remain possible after this choice.
    Q_INVOKABLE bool selectTheme(const QString &themeId);
    // Discards the whole draft and returns to last confirmed values. Rejected
    // while a commit sequence is in flight so cancel cannot fake success.
    Q_INVOKABLE bool cancelDraft();
    // Starts the per-key optimistic commit sequence for the dirty draft diff.
    Q_INVOKABLE bool applyDraft();
    // Safe transport/authority refresh; never resubmits a write.
    // Confirmed Accessibility text scale, owned by the Accessibility route and
    // only mirrored here so the preview shows the size windows will really
    // use (fonts.pointSize x text scale, ADR-0456). Default 1.0.
    void setPreviewTextScale(double scale);
    Q_INVOKABLE void retry();

    // ADR-0286 draft edits for one scope: `display` is an ADR-0017 stable id
    // or empty for every display, `desktop` a compositor desktop id or empty
    // for every desktop. Both empty edits `appearance.wallpaper` itself.
    // Refused (false, draft unchanged) when editing is not allowed or the
    // scope or wallpaper is invalid, or the choice ceiling is reached.
    Q_INVOKABLE bool setWallpaperFor(const QString &display, const QString &desktop,
                                     const QString &wallpaper);
    // Removes one scope's own choice so it follows the next broader one
    // again. The everywhere scope cannot be removed.
    Q_INVOKABLE bool clearWallpaperFor(const QString &display, const QString &desktop);
    // What the scope shows under the draft: {explicit, value, scope, label,
    // previewUrl}. `scope` names the choice in effect: "display-desktop",
    // "display", "desktop", or "everywhere" (ADR-0286 precedence).
    Q_INVOKABLE QVariantMap wallpaperChoiceFor(const QString &display,
                                               const QString &desktop) const;

Q_SIGNALS:
    void installedThemesChanged();
    void stateChanged();
    void draftChanged();
    void previewChanged();
    void saveResultsChanged();
    void wallpaperTargetsChanged();
    void wallpaperAssignmentsChanged();

private:
    enum class State { Loading, Ready, Saving, Conflict, Unavailable };

    struct CommitIntent final {
        QString key;
        QVariant value;
    };

    enum class SaveResultState {
        NotAttempted,
        Applied,
        Conflict,
        Failed,
        Uncertain,
    };

    struct SaveResult final {
        QString key;
        SaveResultState state = SaveResultState::NotAttempted;
        QString message;
    };

    void handleClientState();
    void handleSnapshot();
    void handleCommit(
        const QindaQt::Services::SettingsClient::CommitOutcome &outcome);
    void handleUncertain(const QString &message);

    void setState(State state, QString transientError = {});
    void setAuthorityReady(bool ready);
    void setConfirmed(AppearanceValues values);
    void refreshValidationAndPreview();
    void publishPreviewTokens();
    [[nodiscard]] bool startApplySequence();
    void writeNextQueuedKey();
    void abortSequence();
    void beginSaveResults();
    void updateSaveResult(const QString &key, SaveResultState state,
                          QString message = {});
    void clearSaveResults();
    [[nodiscard]] static QString saveResultStateToken(SaveResultState state);
    [[nodiscard]] static QString saveResultStateLabel(SaveResultState state);
    [[nodiscard]] QSet<QString> installedThemeIds() const;
    // Preview file URL and human name of one wallpaper preference value.
    [[nodiscard]] QUrl previewUrlFor(const QString &value) const;
    [[nodiscard]] QString wallpaperLabel(const QString &value) const;
    void noteConfirmedWallpaperAssignments(const QVariantMap &values);

    QindaQt::Services::SettingsClient::SettingsClient &m_client;
    AppearancePreview m_preview;
    QVector<Themes::DecorationThemeSpec> m_decorations;
    Qt::ColorScheme m_platformScheme;
    QVariantList m_bundledWallpapers;
    UserWallpaperCatalog m_userWallpaperCatalog;
    QStringList m_installedMonospaceFamilies;
    QPointer<DesignTokens::TokenFacade> m_previewFacade;
    double m_previewTextScale = 1.0;
    QPointer<WallpaperTargetCatalog> m_wallpaperTargets;
    bool m_wallpaperAssignmentsUnreadable = false;

    State m_state = State::Loading;
    AppearanceValues m_confirmed;
    AppearanceValues m_draft;
    QString m_transientError;
    QString m_confirmedError;
    QString m_confirmedOwner;
    QString m_confirmedEpoch;
    AppearanceValidation m_validation;
    AppearanceResolution m_resolution;
    bool m_hasBaseline = false;
    bool m_authorityReady = false;
    bool m_sequenceActive = false;
    bool m_waitingFinalSnapshot = false;
    bool m_conflictIntent = false;
    QSet<QString> m_dirtyKeys;
    QList<CommitIntent> m_queue;
    QList<SaveResult> m_saveResults;
};

} // namespace QindaQt::Apps::SettingsAppearance
