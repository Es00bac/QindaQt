// SPDX-License-Identifier: GPL-3.0-or-later
#include "frame_strip_capture.h"
#include "studio_document.h"
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQuickItem>
#include <QQuickItemGrabResult>
#include <QSaveFile>
#include <QTimer>
#include <QSet>

FrameStripCapture::FrameStripCapture(StudioDocument &document, QQuickItem &frame, QObject *parent)
    : QObject(parent), m_document(document), m_frame(&frame) {}
bool FrameStripCapture::start(const QString &directory, const QString &numbers, QString *error) {
  const auto fail = [error](const char *why) { if (error) *error = QString::fromLatin1(why); return false; };
  const auto parts = numbers.split(','); QSet<int> seen;
  if (parts.isEmpty() || parts.size() > 48) return fail("Choose 1 to 48 review frame numbers");
  for (const auto &text : parts) {
    bool ok = false; const auto value = text.toInt(&ok);
    if (!ok || value < 0 || value > 36000 || seen.contains(value)) return fail("Invalid or duplicate review frame");
    seen.insert(value); m_frames.push_back(value);
  }
  // A new directory keeps an offline export from overwriting another review.
  if (QFileInfo::exists(directory) || !QDir().mkpath(directory)) return fail("Review output must be a new directory");
  m_directory = directory; m_document.setPlaying(false);
  QTimer::singleShot(1200,this,&FrameStripCapture::next); return true;
}
void FrameStripCapture::next() {
  if (!m_frame) { Q_EMIT finished(false); return; }
  if (m_index >= m_frames.size()) {
    QJsonArray frames; for (int value : m_frames) frames.push_back(value);
    auto *score = m_document.score();
    QSaveFile index(m_directory + QStringLiteral("/frames.json"));
    const auto document = QJsonDocument::fromJson(m_document.text().toUtf8()).object();
    const QJsonObject manifest{{"frames",frames},{"cadence",document.value("cadence")},
      {"durationSeconds",score->property("duration").toDouble()},
      {"captures",m_evidence},
      {"render",QStringLiteral("Native item grabs for offline review; not playback timing evidence")}};
    const auto bytes = QJsonDocument(manifest).toJson();
    const bool ok = index.open(QIODevice::WriteOnly) && index.write(bytes) == bytes.size() && index.commit();
    Q_EMIT finished(ok); return;
  }
  const auto document = QJsonDocument::fromJson(m_document.text().toUtf8()).object();
  const int cadence = document.value("cadence").toInt(24);
  m_document.seek(double(m_frames[m_index])/cadence);
  m_readyWait.start();
  QTimer::singleShot(0,this,&FrameStripCapture::waitForArtwork);
}
void FrameStripCapture::waitForArtwork() {
  if (!m_frame || m_frame->property("sceneFailed").toBool() || m_readyWait.elapsed()>10000) {
    qWarning().noquote() << "Artwork export failed or timed out:" << (m_frame ? m_frame->property("assetStatus").toString() : QStringLiteral("Review surface gone"));
    Q_EMIT finished(false); return;
  }
  // Offline-only bounded wait on the scene's public readiness projection.
  // A fixed delay can silently capture a blank async background after a cut.
  if (!m_frame->property("assetsReady").toBool()) {
    QTimer::singleShot(50,this,&FrameStripCapture::waitForArtwork); return;
  }
  QTimer::singleShot(100,this,[this] {
    if (!m_frame) { Q_EMIT finished(false); return; }
    // A cut can initially expose the previous slot's Ready value while QML
    // settles and starts decoding its replacement. Never export that old view.
    if (!m_frame->property("assetsReady").toBool() || m_frame->property("sceneFailed").toBool()) {
      waitForArtwork(); return;
    }
    const auto result = m_frame->grabToImage();
    if (!result) { Q_EMIT finished(false); return; }
    connect(result.get(),&QQuickItemGrabResult::ready,this,[this,result] {
      const auto path = m_directory + QStringLiteral("/frame-%1.png").arg(m_frames[m_index],5,10,QChar('0'));
      if (result->image().isNull() || !result->saveToFile(path)) { Q_EMIT finished(false); return; }
      m_evidence.append(QJsonObject{{"frame",m_frames[m_index]},
        {"sequenceSeconds",m_document.seconds()},
        {"shot",QJsonObject::fromVariantMap(m_document.score()->property("shot").toMap())},
        {"assetStatus",m_frame->property("assetStatus").toString()}});
      ++m_index; QTimer::singleShot(0,this,&FrameStripCapture::next);
    },Qt::SingleShotConnection);
  });
}
