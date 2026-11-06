// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qindaqt/screensaver_animation/score.h>
#include <qindaqt/screensaver_animation/scene_residency.h>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSet>
#include <QtQml/qqml.h>
#include <algorithm>
#include <cmath>

static void initializeAnimationResources() {
  Q_INIT_RESOURCE(animation_surfaces);
  Q_INIT_RESOURCE(animation_shaders);
}
namespace QindaQt::Animation {
namespace {
struct Key { double time; double value; QString easing; };
struct Track { QString name; bool cel = true; QVector<Key> keys; };
struct Shot { QString id; QString scene; QString layout; QString name; double duration; QVector<Track> tracks; };
constexpr qsizetype MaxBytes = 256 * 1024;
bool finite(double value) { return std::isfinite(value); }
bool identifier(const QString &s) {
  if (s.isEmpty() || s.size() > 80) return false;
  for (const auto c : s) if (!(c.isLetterOrNumber() || c == '.' || c == '-' || c == '_')) return false;
  return true;
}
double sample(const Track &track, double time) {
  const auto &keys = track.keys;
  if (time <= keys.front().time) return keys.front().value;
  const auto next = std::upper_bound(keys.cbegin(), keys.cend(), time,
      [](double t, const Key &key) { return t < key.time; });
  if (next == keys.cend()) return keys.back().value;
  const auto &a = *(next - 1); const auto &b = *next;
  double u = (time - a.time) / (b.time - a.time);
  if (a.easing == QLatin1String("hold")) return a.value;
  if (a.easing == QLatin1String("smooth")) u = u * u * (3 - 2 * u);
  else if (a.easing == QLatin1String("in")) u = u * u;
  else if (a.easing == QLatin1String("out")) u = 1 - (1 - u) * (1 - u);
  return a.value + (b.value - a.value) * u;
}
bool parse(const QJsonObject &doc, QVector<Shot> &shots, int &cadence, QString &error) {
  const auto fail = [&](const char *why) { error = QString::fromLatin1(why); return false; };
  if (QJsonDocument(doc).toJson(QJsonDocument::Compact).size() > MaxBytes ||
      doc.value("schemaVersion").toInt() != 1) return fail("Unsupported or oversized animation document");
  cadence = doc.value("cadence").toInt();
  if (cadence != 12 && cadence != 24 && cadence != 30 && cadence != 60)
    return fail("Cadence must be 12, 24, 30 or 60 drawn poses per second");
  const auto rows = doc.value("shots").toArray();
  if (rows.isEmpty() || rows.size() > 64) return fail("A sequence needs 1 to 64 shots");
  QSet<QString> ids; double total = 0; int totalKeys = 0;
  for (const auto &row : rows) {
    const auto obj = row.toObject();
    Shot shot{obj.value("id").toString(), obj.value("scene").toString(),
        obj.value("layout").toString(), obj.value("name").toString(), obj.value("duration").toDouble(-1), {}};
    if ((!obj.value("layout").isUndefined() && !obj.value("layout").isString()) ||
        !identifier(shot.id) || !identifier(shot.scene) || (!shot.layout.isEmpty() && !identifier(shot.layout)) || ids.contains(shot.id) ||
        shot.name.size() > 160 || !finite(shot.duration) || shot.duration < 0.25 || shot.duration > 90)
      return fail("Invalid shot identity, duration or duplicate cut");
    ids.insert(shot.id); total += shot.duration;
    const auto tracks = obj.value("tracks").toObject();
    if (tracks.size() > 128) return fail("A shot may have at most 128 motion tracks");
    for (auto it = tracks.begin(); it != tracks.end(); ++it) {
      if (!identifier(it.key()) || !it.value().isObject()) return fail("Invalid track identity");
      const auto trackObject = it.value().toObject();
      const auto clock = trackObject.value("clock").toString("cel");
      if (clock != QLatin1String("cel") && clock != QLatin1String("continuous")) return fail("Invalid track clock");
      Track track{it.key(), clock == QLatin1String("cel"), {}};
      const auto keys = trackObject.value("keys").toArray();
      if (keys.isEmpty() || keys.size() > 1024) return fail("Invalid key count");
      double previous = -1;
      for (const auto &value : keys) {
        const auto key = value.toArray();
        if (key.size() < 2 || key.size() > 3 || !key[0].isDouble() || !key[1].isDouble())
          return fail("Keys are [seconds, value, optional outgoing easing]");
        const auto t = key[0].toDouble(); const auto v = key[1].toDouble();
        const auto ease = key.size() == 3 ? key[2].toString() : QStringLiteral("smooth");
        if (!finite(t) || !finite(v) || t < 0 || t > shot.duration || t <= previous || std::abs(v) > 100000 ||
            (ease != "linear" && ease != "smooth" && ease != "in" && ease != "out" && ease != "hold"))
          return fail("Invalid key time, value or easing");
        previous = t; track.keys.push_back({t, v, ease});
        if (++totalKeys > 8192) return fail("Sequence exceeds the key budget");
      }
      shot.tracks.push_back(std::move(track));
    }
    shots.push_back(std::move(shot));
  }
  if (total > 600) return fail("A sequence may be at most ten minutes");
  return true;
}
}
class Score::Private {
public:
  QUrl source;
  QJsonObject document;
  QVector<Shot> shots;
  QVariantMap pose;
  QVariantMap shot, upcoming;
  QString error, setting;
  double seconds = 0, duration = 0, local = 0;
  int cadence = 24, index = -1;
};
Score::Score(QObject *parent) : QObject(parent), d(std::make_unique<Private>()) {}
Score::~Score() = default;
QUrl Score::source() const { return d->source; }
double Score::seconds() const { return d->seconds; }
QString Score::setting() const { return d->setting; }
double Score::duration() const { return d->duration; }
double Score::localSeconds() const { return d->local; }
int Score::shotIndex() const { return d->index; }
QVariantMap Score::shot() const { return d->shot; }
QVariantMap Score::upcomingShot() const { return d->upcoming; }
QVariantMap Score::pose() const { return d->pose; }
QVariantMap Score::poseAtTrackValue(const QString &name, double value) const {
  if (!finite(value) || d->index<0 || d->index>=d->shots.size()) return {};
  const auto &shot=d->shots[d->index];
  const auto found=std::find_if(shot.tracks.cbegin(),shot.tracks.cend(),
      [&](const Track &track) { return track.name==name; });
  if (found==shot.tracks.cend() || found->cel || found->keys.size()<2) return {};
  const auto &keys=found->keys;
  const bool increasing=keys.back().value>keys.front().value;
  for (qsizetype i=1;i<keys.size();++i)
    if (keys[i-1].easing=="hold" || (increasing ? keys[i].value<=keys[i-1].value : keys[i].value>=keys[i-1].value)) return {};
  if (value<std::min(keys.front().value,keys.back().value) || value>std::max(keys.front().value,keys.back().value)) return {};
  double lo=keys.front().time,hi=keys.back().time;
  for (int i=0;i<40;++i) {
    const double mid=(lo+hi)/2;
    if ((sample(*found,mid)<value)==increasing) lo=mid; else hi=mid;
  }
  const double time=value==keys.front().value ? keys.front().time
      : value==keys.back().value ? keys.back().time : (lo+hi)/2;
  const double cel=std::floor((time+1e-8)*d->cadence)/d->cadence;
  QVariantMap pose;
  for (const auto &track:shot.tracks) pose.insert(track.name,sample(track,track.cel ? cel : time));
  return pose;
}
QString Score::error() const { return d->error; }
bool Score::valid() const { return !d->shots.isEmpty(); }
QJsonObject Score::document() const { return d->document; }
void Score::setSource(const QUrl &source) { if (source == d->source) return; d->source = source; reload(); Q_EMIT sourceChanged(); }
void Score::setSeconds(double seconds) {
  if (!finite(seconds) || seconds < 0 || seconds == d->seconds) return;
  d->seconds = seconds; evaluate(); Q_EMIT frameChanged();
}
void Score::setSetting(const QString &setting) {
  if (d->setting == setting) return;
  d->setting = setting; evaluate(); Q_EMIT frameChanged();
}
void Score::reload() {
  QString path;
  if (d->source.isLocalFile()) path = d->source.toLocalFile();
  else if (d->source.scheme() == QLatin1String("qrc")) path = ':' + d->source.path();
  QFile file(path);
  if (path.isEmpty() || !file.open(QIODevice::ReadOnly) || file.size() > MaxBytes) {
    d->error = QStringLiteral("Animation source must be a readable bounded local document");
    Q_EMIT documentChanged(); return;
  }
  QJsonParseError error;
  const auto doc = QJsonDocument::fromJson(file.read(MaxBytes + 1), &error);
  if (error.error != QJsonParseError::NoError || !doc.isObject()) {
    d->error = QStringLiteral("Animation JSON is malformed"); Q_EMIT documentChanged(); return;
  }
  replaceDocument(doc.object());
}
bool Score::replaceDocument(const QJsonObject &document) {
  QVector<Shot> shots; int cadence = 24; QString error;
  if (!parse(document, shots, cadence, error)) {
    d->error = error; Q_EMIT documentChanged(); return false;
  }
  d->document = document; d->shots = std::move(shots); d->cadence = cadence;
  d->error.clear(); evaluate(); Q_EMIT documentChanged(); Q_EMIT frameChanged(); return true;
}
void Score::evaluate() {
  d->duration = 0; d->upcoming.clear();
  for (const auto &shot : d->shots)
    if (d->setting.isEmpty() || d->setting == QLatin1String("cycle") || shot.scene == d->setting)
      d->duration += shot.duration;
  if (d->duration <= 0) { d->index = -1; d->pose.clear(); d->shot.clear(); d->local = 0; return; }
  double t = std::fmod(d->seconds, d->duration);
  for (qsizetype i = 0; i < d->shots.size(); ++i) {
    const auto &shot = d->shots[i];
    if (!d->setting.isEmpty() && d->setting != QLatin1String("cycle") && shot.scene != d->setting) continue;
    if (t >= shot.duration) { t -= shot.duration; continue; }
    d->index = int(i); d->local = t;
    d->shot = {{"id", shot.id}, {"scene", shot.scene}, {"layout", shot.layout}, {"name", shot.name}, {"duration", shot.duration}};
    for (qsizetype step=1; step<d->shots.size(); ++step) {
      const auto &next=d->shots[(i+step)%d->shots.size()];
      if (!d->setting.isEmpty() && d->setting!="cycle" && next.scene!=d->setting) continue;
      if (next.scene==shot.scene && next.layout==shot.layout) continue;
      d->upcoming={{"id",next.id},{"scene",next.scene},{"layout",next.layout},{"name",next.name},{"duration",next.duration}};
      break;
    }
    d->pose.clear();
    // AGENT-GUARD: quantize authored cel channels, never the camera clock.
    // A refresh-rate option must not silently change a character's acting.
    const double cel = std::floor((t + 1e-8) * d->cadence) / d->cadence;
    for (const auto &track : shot.tracks) d->pose.insert(track.name, sample(track, track.cel ? cel : t));
    return;
  }
}
void registerTypes() {
  initializeAnimationResources();
  static const int residency = qmlRegisterType<SceneResidency>("QindaQt.Animation",1,0,"SceneResidency");
  Q_UNUSED(residency);
  static const int registered = qmlRegisterType<Score>("QindaQt.Animation", 1, 0, "AnimationScore");
  static const int painted = qmlRegisterType(QUrl(QStringLiteral("qrc:/qindaqt/animation/PaintedBust.qml")),
      "QindaQt.Animation", 1, 0, "PaintedBust");
  static const int level = qmlRegisterType(QUrl(QStringLiteral("qrc:/qindaqt/animation/PaintedLevel.qml")),
      "QindaQt.Animation", 1, 0, "PaintedLevel");
  static const int projected = qmlRegisterType(QUrl(QStringLiteral("qrc:/qindaqt/animation/ProjectedSurface.qml")),
      "QindaQt.Animation", 1, 0, "ProjectedSurface");
  static const int living = qmlRegisterType(QUrl(QStringLiteral("qrc:/qindaqt/animation/LivingPlate.qml")),
      "QindaQt.Animation", 1, 0, "LivingPlate");
  Q_UNUSED(registered)
  Q_UNUSED(painted)
  Q_UNUSED(level)
  Q_UNUSED(projected)
  Q_UNUSED(living)
}
}
