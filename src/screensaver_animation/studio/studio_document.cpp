// SPDX-License-Identifier: GPL-3.0-or-later
#include "studio_document.h"
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QQuickWindow>
#include <QSaveFile>
#include <algorithm>
#include <cmath>
#include <vector>

StudioDocument::StudioDocument(const QString &path, QObject *parent) : QObject(parent), m_path(path) {
  QFile file(path);
  if (file.open(QIODevice::ReadOnly) && file.size() <= 256 * 1024) m_saved = file.readAll();
  m_score.setSource(QUrl::fromLocalFile(QFileInfo(path).absoluteFilePath()));
  m_error = m_score.error();
  const auto copyDrawings = [this] {
    if (!m_score.valid()) return;
    m_previous.replaceDocument(m_score.document()); m_following.replaceDocument(m_score.document());
    updateReferences();
  };
  connect(&m_score, &QindaQt::Animation::Score::documentChanged, this, copyDrawings);
  copyDrawings();
  connect(&m_clock, &QindaQt::Screensaver::FrameClock::advanced, this, [this] {
    if (m_playing) {
      const auto before = m_score.shotIndex();
      m_score.setSeconds(m_offset + m_clock.seconds());
      updateReferences();
      if (before != m_score.shotIndex()) Q_EMIT shotChanged();
      Q_EMIT frameChanged();
    }
  });
}
QObject *StudioDocument::score() { return &m_score; }
QObject *StudioDocument::previousScore() { return &m_previous; }
QObject *StudioDocument::followingScore() { return &m_following; }
void StudioDocument::updateReferences() {
  const auto cadence = m_score.document().value("cadence").toInt(24);
  m_previous.setSeconds(qMax(0.0,m_score.seconds() - 2.0/cadence));
  m_following.setSeconds(m_score.seconds() + 2.0/cadence);
}
double StudioDocument::seconds() const { return m_score.seconds(); }
bool StudioDocument::playing() const { return m_playing; }
bool StudioDocument::modified() const { return m_modified; }
QString StudioDocument::error() const { return m_error; }
QString StudioDocument::text() const { return QString::fromUtf8(QJsonDocument(m_score.document()).toJson()); }
QStringList StudioDocument::shots() const {
  QStringList result;
  for (const auto &value : m_score.document().value("shots").toArray()) {
    const auto row = value.toObject();
    result.push_back(row.value("id").toString() + QStringLiteral(" · ") + row.value("name").toString());
  }
  return result;
}
QStringList StudioDocument::tracks() const {
  const auto shots = m_score.document().value("shots").toArray();
  if (m_score.shotIndex() < 0 || m_score.shotIndex() >= shots.size()) return {};
  return shots[m_score.shotIndex()].toObject().value("tracks").toObject().keys();
}
void StudioDocument::attach(QQuickWindow &window) {
  connect(&window, &QQuickWindow::frameSwapped, &m_clock, &QindaQt::Screensaver::FrameClock::framePresented);
  connect(&m_clock,&QindaQt::Screensaver::FrameClock::advanced,&window,[this,&window] {
    // Clean preview has no changing GUI time label to keep held drawings alive.
    // The compositor presentation still gates every subsequent clock advance.
    if (m_playing && window.isVisible()) window.update();
  });
}
void StudioDocument::seek(double seconds) {
  if (!std::isfinite(seconds)) return;
  setPlaying(false); const auto before = m_score.shotIndex();
  m_score.setSeconds(qBound(0.0, seconds, 600.0));
  updateReferences();
  if (before != m_score.shotIndex()) Q_EMIT shotChanged();
  Q_EMIT frameChanged();
}
void StudioDocument::setPlaying(bool playing) {
  if (m_playing == playing) return;
  m_playing = playing; m_offset = m_score.seconds(); m_clock.configure(playing, 60); Q_EMIT changed();
}
void StudioDocument::selectShot(int index) {
  const auto shots = m_score.document().value("shots").toArray();
  if (index < 0 || index >= shots.size()) return;
  double time = 0;
  for (int i = 0; i < index; ++i) time += shots[i].toObject().value("duration").toDouble();
  seek(time);
}
void StudioDocument::step(int frames) {
  const auto cadence = m_score.document().value("cadence").toInt(24);
  seek((std::floor(m_score.seconds() * cadence + 1e-6) + frames) / cadence);
}
double StudioDocument::value(const QString &track) const { return m_score.pose().value(track).toDouble(); }
QString StudioDocument::trackClock(const QString &track) const {
  const auto shots=m_score.document().value("shots").toArray();
  if (m_score.shotIndex()<0 || m_score.shotIndex()>=shots.size()) return "cel";
  return shots[m_score.shotIndex()].toObject().value("tracks").toObject().value(track).toObject().value("clock").toString("cel");
}
bool StudioDocument::replaceShot(const QJsonObject &shot) {
  auto doc = m_score.document(); auto shots = doc.value("shots").toArray();
  const int index = m_score.shotIndex();
  if (index < 0 || index >= shots.size()) return false;
  shots[index] = shot; doc["shots"] = shots;
  if (!m_score.replaceDocument(doc)) { m_error = m_score.error(); Q_EMIT changed(); return false; }
  m_error.clear(); m_modified = true; Q_EMIT changed(); Q_EMIT documentEdited(); Q_EMIT shotChanged(); return true;
}
bool StudioDocument::key(const QString &track, double value, const QString &easing, const QString &clock) {
  if (!clock.isEmpty() && clock!="cel" && clock!="continuous") return false;
  setPlaying(false);
  const auto shots = m_score.document().value("shots").toArray();
  if (m_score.shotIndex() < 0 || m_score.shotIndex() >= shots.size() || !std::isfinite(value)) return false;
  auto shot = shots[m_score.shotIndex()].toObject(); auto tracks = shot.value("tracks").toObject();
  auto row = tracks.value(track).toObject(); auto keys = row.value("keys").toArray();
  const auto cadence = m_score.document().value("cadence").toInt(24);
  const double time = std::floor(m_score.localSeconds() * cadence + 1e-6) / cadence;
  QJsonArray replaced;
  for (const auto &k : keys) if (std::abs(k.toArray()[0].toDouble() - time) > 1e-5) replaced.append(k);
  replaced.append(QJsonArray{time, value, easing});
  std::vector<QJsonValue> sorted; sorted.reserve(size_t(replaced.size()));
  for (const auto &k : replaced) sorted.push_back(k);
  std::sort(sorted.begin(), sorted.end(), [](const auto &a, const auto &b) { return a.toArray()[0].toDouble() < b.toArray()[0].toDouble(); });
  keys = {}; for (const auto &k : sorted) keys.append(k);
  if (!clock.isEmpty()) row["clock"]=clock;
  else if (!row.contains("clock")) row["clock"] = "cel";
  row["keys"] = keys; tracks[track] = row; shot["tracks"] = tracks; return replaceShot(shot);
}
bool StudioDocument::removeKey(const QString &track) {
  setPlaying(false); const auto shots = m_score.document().value("shots").toArray();
  if (m_score.shotIndex() < 0 || m_score.shotIndex() >= shots.size()) return false;
  auto shot = shots[m_score.shotIndex()].toObject(); auto tracks = shot.value("tracks").toObject();
  auto row = tracks.value(track).toObject(); const auto keys = row.value("keys").toArray(); QJsonArray kept;
  const auto cadence = m_score.document().value("cadence").toInt(24);
  const double time = std::floor(m_score.localSeconds() * cadence + 1e-6) / cadence;
  for (const auto &k : keys) if (std::abs(k.toArray()[0].toDouble() - time) > 1e-5) kept.append(k);
  if (kept.isEmpty()) tracks.remove(track); else { row["keys"] = kept; tracks[track] = row; }
  shot["tracks"] = tracks; return replaceShot(shot);
}
bool StudioDocument::replaceText(const QString &text) {
  setPlaying(false); QJsonParseError error;
  const auto doc = QJsonDocument::fromJson(text.toUtf8(), &error);
  if (text.size() > 256 * 1024 || error.error != QJsonParseError::NoError || !doc.isObject()) {
    m_error = QStringLiteral("Invalid or oversized JSON; current animation retained"); Q_EMIT changed(); return false;
  }
  if (!m_score.replaceDocument(doc.object())) { m_error = m_score.error(); Q_EMIT changed(); return false; }
  m_modified = true; m_error.clear(); Q_EMIT changed(); Q_EMIT documentEdited(); Q_EMIT shotChanged(); Q_EMIT frameChanged(); return true;
}
bool StudioDocument::save() {
  const auto fail = [this](const QString &reason) { m_error = reason; Q_EMIT changed(); return false; };
  if (!m_score.valid()) return fail(QStringLiteral("A valid animation is required"));
  if (QFileInfo(m_path).isSymLink()) return fail(QStringLiteral("Refusing to replace a symlink"));
  QFile original(m_path);
  if (!original.open(QIODevice::ReadOnly) || original.size() > 256 * 1024 || original.readAll() != m_saved)
    return fail(QStringLiteral("Source changed on disk; reopen it before saving"));
  original.close(); const auto bytes = QJsonDocument(m_score.document()).toJson();
  QSaveFile output(m_path); output.setDirectWriteFallback(false);
  if (!output.open(QIODevice::WriteOnly) || output.write(bytes) != bytes.size() || !output.commit())
    return fail(QStringLiteral("Atomic save failed; original retained"));
  QFile readback(m_path);
  if (!readback.open(QIODevice::ReadOnly) || readback.readAll() != bytes)
    return fail(QStringLiteral("Save readback did not match; reopen before further edits"));
  m_saved = bytes; m_modified = false; m_error.clear(); Q_EMIT changed(); return true;
}
