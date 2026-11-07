// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "chooser_preview.h"
#include <QWidget>
class QLabel;
// Right-hand thumbnail pane. Loading runs on the global thread pool; the
// result returns by queued call and is applied only if it still belongs to the
// latest request. Threading: all members GUI thread; workers touch only the
// shared cancel flag and their own copy of the inputs.
class ChooserPreviewPane final : public QWidget {
    Q_OBJECT
public:
    explicit ChooserPreviewPane(QWidget *parent = nullptr);
    ~ChooserPreviewPane() override;
    // Cache root is injectable for tests; defaults to GenericCacheLocation.
    void setCacheRoot(const QString &root) { m_cacheRoot = root; }
    // Starts an async preview of `path`, cancelling any earlier request.
    void showFile(const QString &path);
    // Cancels pending work and shows the empty hint.
    void clear();
    // AGENT-GUARD: a result is applied only when `generation` equals the
    // latest request generation, so a slow decode for a previous selection can
    // never replace the current one. Public so tests can inject stale results.
    bool applyResult(quint64 generation, const ChooserPreview::Result &result);
    quint64 generation() const { return m_generation; }
    bool hasImage() const;
private:
    void cancelPending();
    void showIcon(const QString &iconName);
    QLabel *m_image, *m_text;
    QString m_cacheRoot;
    quint64 m_generation = 0;
    std::shared_ptr<std::atomic_bool> m_cancel;
};
