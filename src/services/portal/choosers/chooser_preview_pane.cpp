// SPDX-License-Identifier: GPL-3.0-or-later
#include "chooser_preview_pane.h"
#include <QIcon>
#include <QLabel>
#include <QPointer>
#include <QRunnable>
#include <QStandardPaths>
#include <QThreadPool>
#include <QVBoxLayout>
namespace {
class PreviewTask final : public QRunnable {
public:
    PreviewTask(QPointer<ChooserPreviewPane> pane, quint64 generation, QString path, QString cache, std::shared_ptr<std::atomic_bool> cancel)
        : m_pane(std::move(pane)), m_generation(generation), m_path(std::move(path)), m_cache(std::move(cache)), m_cancel(std::move(cancel)) {}
    void run() override {
        auto result = ChooserPreview::load(m_path, m_cache, *m_cancel);
        if (*m_cancel || !m_pane) return;
        QMetaObject::invokeMethod(m_pane.data(), [pane = m_pane, generation = m_generation, result = std::move(result)] {
            if (pane) pane->applyResult(generation, result);
        }, Qt::QueuedConnection);
    }
private:
    QPointer<ChooserPreviewPane> m_pane; quint64 m_generation; QString m_path, m_cache; std::shared_ptr<std::atomic_bool> m_cancel;
};
}
ChooserPreviewPane::ChooserPreviewPane(QWidget *parent)
    : QWidget(parent), m_image(new QLabel(this)), m_text(new QLabel(this)),
      m_cacheRoot(QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation)) {
    setObjectName(QStringLiteral("portalPreview")); setMinimumWidth(180);
    auto *layout = new QVBoxLayout(this);
    m_image->setObjectName(QStringLiteral("portalPreviewImage")); m_image->setAlignment(Qt::AlignCenter);
    m_image->setMinimumSize(160, 160); m_image->setAccessibleName(tr("Preview"));
    m_text->setObjectName(QStringLiteral("portalPreviewText")); m_text->setTextFormat(Qt::PlainText);
    m_text->setWordWrap(true); m_text->setAlignment(Qt::AlignHCenter | Qt::AlignTop);
    layout->addWidget(m_image, 1); layout->addWidget(m_text);
    clear();
}
ChooserPreviewPane::~ChooserPreviewPane() { cancelPending(); }
void ChooserPreviewPane::cancelPending() { if (m_cancel) *m_cancel = true; m_cancel.reset(); ++m_generation; }
void ChooserPreviewPane::showIcon(const QString &iconName) { m_image->setPixmap(QIcon::fromTheme(iconName).pixmap(96, 96)); }
void ChooserPreviewPane::clear() {
    cancelPending(); m_image->clear(); m_text->setText(tr("Select an image or video to preview it."));
}
bool ChooserPreviewPane::hasImage() const { return !m_image->pixmap().isNull(); }
void ChooserPreviewPane::showFile(const QString &path) {
    cancelPending();
    if (ChooserPreview::kindFor(path) == ChooserPreview::Kind::None) { clear(); return; }
    m_cancel = std::make_shared<std::atomic_bool>(false);
    m_image->clear(); m_text->setText(tr("Loading preview…"));
    QThreadPool::globalInstance()->start(new PreviewTask(this, m_generation, path, m_cacheRoot, m_cancel));
}
bool ChooserPreviewPane::applyResult(quint64 generation, const ChooserPreview::Result &result) {
    if (generation != m_generation || result.kind == ChooserPreview::Kind::None) return false;
    if (!result.image.isNull()) m_image->setPixmap(QPixmap::fromImage(result.image));
    else showIcon(result.kind == ChooserPreview::Kind::Video ? QStringLiteral("video-x-generic") : QStringLiteral("image-x-generic"));
    m_text->setText(result.name + QLatin1Char('\n') + result.details);
    return true;
}
