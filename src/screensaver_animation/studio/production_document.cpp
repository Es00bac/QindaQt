// SPDX-License-Identifier: GPL-3.0-or-later
#include "production_document.h"
#include <QRegularExpression>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSaveFile>
#include <QTemporaryFile>
#include <QUrl>
#include <cmath>
#include <utility>
namespace {
bool bounded(double value,double limit=100000) { return std::isfinite(value) && std::abs(value)<limit; }
QByteArray bytes(const QJsonArray &scenes) { return QJsonDocument(scenes).toJson(); }
}
ProductionDocument::ProductionDocument(QString package,QString validator,QObject *parent)
    : QObject(parent),m_package(std::move(package)),m_validator(std::move(validator)) {
  QFile file(m_package+"/city/scenes.json");
  if (!file.open(QIODevice::ReadOnly) || file.size()>4*1024*1024) return;
  m_diskSource=file.readAll(); const auto document=QJsonDocument::fromJson(m_diskSource);
  if (!document.isArray() || document.array().isEmpty() || document.array().size()>31) return;
  m_scenes=document.array(); m_saved=bytes(m_scenes); m_available=true;
  m_timeout.setSingleShot(true); m_timeout.setInterval(5000);
  connect(&m_timeout,&QTimer::timeout,this,[this] { m_validation.kill(); finish(false,"Artwork validation timed out; source unchanged"); });
  connect(&m_validation,&QProcess::errorOccurred,this,[this](QProcess::ProcessError) {
    if (m_busy) finish(false,"Could not run the fixed local artwork validator: "+m_validation.errorString());
  });
  connect(&m_validation,qOverload<int,QProcess::ExitStatus>(&QProcess::finished),this,[this](int code,QProcess::ExitStatus status) {
    if (!m_busy) return;
    if (status!=QProcess::NormalExit || code!=0) {
      finish(false,QString::fromUtf8(m_validation.readAllStandardError()).left(2048)); return;
    }
    const auto bundle=QJsonDocument::fromJson(m_validation.readAllStandardOutput());
    const QStringList paths{"city/scenes.json","city/SceneIndex.js","score.json","manifest.json"};
    if (!bundle.isObject() || bundle.object().size()!=paths.size()) { finish(false,"Invalid validator file bundle"); return; }
    for (const auto &path:paths) if (!bundle.object().value(path).isString()) { finish(false,"Incomplete validator file bundle"); return; }
    for (const auto &path:paths) {
      QFile input(m_package+'/'+path);
      if (QFileInfo(m_package+"/city").isSymLink() || QFileInfo(input.fileName()).isSymLink() || !input.open(QIODevice::ReadOnly) || input.readAll()!=m_inputs.value(path)) {
        finish(false,"Package changed during validation; draft retained, no files replaced"); return;
      }
    }
    // Source precedes derived index; an interrupted multi-file save stays dirty
    // and the existing --check diagnoses regeneration. No partial file writes.
    for (const auto &path:paths) {
      QSaveFile output(m_package+'/'+path); const auto content=bundle.object().value(path).toString().toUtf8();
      if (!output.open(QIODevice::WriteOnly) || output.write(content)!=content.size() || !output.commit()) {
        finish(false,"Could not save "+path+"; keep this document open and retry or regenerate the index"); return;
      }
      if (path=="city/scenes.json") m_diskSource=content;
    }
    m_saved=bytes(m_scenes); finish(true);
  });
}
ProductionDocument::~ProductionDocument() {
  m_busy=false; m_timeout.stop();
  if (m_validation.state()!=QProcess::NotRunning) { m_validation.kill(); m_validation.waitForFinished(1000); }
  if (!m_candidatePath.isEmpty()) QFile::remove(m_candidatePath);
}
bool ProductionDocument::available() const { return m_available; }
bool ProductionDocument::modified() const { return bytes(m_scenes)!=m_saved; }
bool ProductionDocument::busy() const { return m_busy; }
QString ProductionDocument::error() const { return m_error; }
QString ProductionDocument::selection() const { return m_scene+(m_layout.isEmpty() ? QString{} : '/'+m_layout); }
int ProductionDocument::performer() const { return m_performer; }
int ProductionDocument::durationFrames() const {
  return m_sceneIndex<0 ? 0 : int(m_scenes[m_sceneIndex].toObject().value("duration").toDouble(14)*24);
}
QVariantMap ProductionDocument::assets() const {
  QVariantMap result;
  for (const auto &value:m_scenes) {
    auto scene=value.toObject(); const auto id=scene.value("id").toString();
    const auto layouts=scene.take("layouts").toArray(); result[id+'/']=scene.toVariantMap();
    for (const auto &view:layouts) { auto layout=view.toObject(); layout["title"]=scene.value("title");
      const auto key=layout.value("id").toString(); layout["id"]=id; result[id+'/'+key]=layout.toVariantMap(); }
  }
  return result;
}
QJsonObject ProductionDocument::picture() const {
  if (m_sceneIndex<0) return {};
  const auto scene=m_scenes[m_sceneIndex].toObject();
  return m_layoutIndex<0 ? scene : scene.value("layouts").toArray()[m_layoutIndex].toObject();
}
QStringList ProductionDocument::performers() const {
  const auto row=picture(); QStringList result;
  if (row.value("action").isObject()) result.append(row.value("action").toObject().value("name").toString());
  for (const auto &value:row.value("performances").toArray()) result.append(value.toObject().value("name").toString());
  return result;
}
QJsonObject ProductionDocument::actor() const {
  const auto row=picture(); int index=m_performer;
  if (row.value("action").isObject()) { if (index==0) return row.value("action").toObject(); --index; }
  const auto cast=row.value("performances").toArray(); return index>=0 && index<cast.size() ? cast[index].toObject() : QJsonObject{};
}
void ProductionDocument::select(const QString &scene,const QString &layout) {
  if (m_busy || (m_scene==scene && m_layout==layout)) return;
  m_scene=scene; m_layout=layout; m_sceneIndex=-1; m_layoutIndex=-1; m_performer=0;
  for (int i=0;i<m_scenes.size();++i) if (m_scenes[i].toObject().value("id").toString()==scene) { m_sceneIndex=i; break; }
  if (m_sceneIndex>=0 && !layout.isEmpty()) {
    const auto layouts=m_scenes[m_sceneIndex].toObject().value("layouts").toArray();
    for (int i=0;i<layouts.size();++i) if (layouts[i].toObject().value("id").toString()==layout) { m_layoutIndex=i; break; }
    if (m_layoutIndex<0) m_sceneIndex=-1;
  }
  Q_EMIT selectionChanged(); Q_EMIT changed();
}
void ProductionDocument::setPerformer(int value) {
  if (m_busy || value<0 || value>=performers().size() || value==m_performer) return;
  m_performer=value; Q_EMIT selectionChanged(); Q_EMIT changed();
}
QVariantList ProductionDocument::drawings() const {
  const auto a=actor(); QVariantList result;
  for (const auto &value:a.value("cels").toArray()) { auto cel=value.toObject();
    cel["url"]=QUrl::fromLocalFile(m_package+"/city/"+cel.value("source").toString(a.value("source").toString())).toString();
    result.append(cel.toVariantMap()); }
  return result;
}
QVariantList ProductionDocument::sheet() const {
  const auto rows=actor().value("exposures").toArray(); QVariantList result;
  for (int i=0;i<rows.size();++i) { const auto row=rows[i].toArray();
    const int end=i+1<rows.size() ? rows[i+1].toArray()[0].toInt() : durationFrames();
    result.append(QVariantMap{{"frame",row[0].toInt()},{"drawing",row[1].toInt()},{"hold",end-row[0].toInt()}}); }
  return result;
}
QVariantList ProductionDocument::corners() const { return picture().value("corners").toArray().toVariantList(); }
QVariantMap ProductionDocument::placement() const {
  const auto a=actor(); return {{"x",a.value("x").toDouble()},{"y",a.value("y").toDouble()},
    {"scale",a.value("scale").toDouble(1)},{"rotation",a.value("rotation").toDouble()},
    {"front",a.value("layer").toString()=="front"}};
}
QVariantMap ProductionDocument::channels() const { return actor().value("channels").toObject().toVariantMap(); }
bool ProductionDocument::replacePicture(const QJsonObject &value) {
  if (m_busy || m_sceneIndex<0) return false;
  if (value==picture()) return true;
  auto scene=m_scenes[m_sceneIndex].toObject();
  if (m_layoutIndex<0) scene=value;
  else { auto layouts=scene.value("layouts").toArray(); layouts[m_layoutIndex]=value; scene["layouts"]=layouts; }
  m_scenes[m_sceneIndex]=scene; m_error.clear(); Q_EMIT assetsChanged(); Q_EMIT changed(); return true;
}
bool ProductionDocument::replaceActor(const QJsonObject &value) {
  if (actor().isEmpty()) return false;
  auto row=picture(); int index=m_performer;
  if (row.value("action").isObject() && index==0) row["action"]=value;
  else { if (row.value("action").isObject()) --index;
    auto cast=row.value("performances").toArray(); cast[index]=value; row["performances"]=cast; }
  return replacePicture(row);
}
bool ProductionDocument::expose(int frame,int drawing) {
  auto a=actor(); const auto count=a.value("cels").toArray().size();
  if (frame<0 || frame>durationFrames() || drawing<0 || drawing>=count) return false;
  auto sheet=a.value("exposures").toArray(); int i=0;
  while (i<sheet.size() && sheet[i].toArray()[0].toInt()<frame) ++i;
  if (i<sheet.size() && sheet[i].toArray()[0].toInt()==frame) sheet[i]=QJsonArray{frame,drawing};
  else { if (sheet.size()>=256) return false; sheet.insert(i,QJsonArray{frame,drawing}); }
  a["exposures"]=sheet; return replaceActor(a);
}
bool ProductionDocument::removeExposure(int frame) {
  if (frame<=0) return false;
  auto a=actor(); auto sheet=a.value("exposures").toArray();
  for (int i=0;i<sheet.size();++i) if (sheet[i].toArray()[0].toInt()==frame) {
    sheet.removeAt(i); a["exposures"]=sheet; return replaceActor(a); }
  return false;
}
bool ProductionDocument::registerDrawing(int drawing,double x,double y,double scale) {
  auto a=actor(); auto cels=a.value("cels").toArray();
  if (drawing<0 || drawing>=cels.size() || !bounded(x) || !bounded(y) || !bounded(scale) || scale<0.1 || scale>4) return false;
  auto cel=cels[drawing].toObject(); cel["pin"]=QJsonArray{x,y}; cel["scale"]=scale; cels[drawing]=cel;
  a["cels"]=cels; return replaceActor(a);
}
bool ProductionDocument::place(double x,double y,double scale,bool front) {
  if (!bounded(x) || !bounded(y) || !bounded(scale) || scale<0.05 || scale>4) return false;
  auto a=actor(); a["x"]=x; a["y"]=y; a["scale"]=scale; a["layer"]=front ? "front" : "behind"; return replaceActor(a);
}
bool ProductionDocument::orient(double degrees) {
  if (!bounded(degrees) || std::abs(degrees)>180) return false;
  auto a=actor(); a["rotation"]=degrees; return replaceActor(a);
}
bool ProductionDocument::bindMotion(const QString &field,const QString &track) {
  static const QRegularExpression name(QStringLiteral("^[a-zA-Z0-9_.-]{1,80}$"));
  if ((field!="x" && field!="y" && field!="rotation" && field!="scale") ||
      (!track.isEmpty() && !name.match(track).hasMatch())) return false;
  auto a=actor(); auto channels=a.value("channels").toObject();
  if (track.isEmpty()) channels.remove(field); else channels[field]=track;
  if (channels.isEmpty()) a.remove("channels"); else a["channels"]=channels;
  return replaceActor(a);
}
bool ProductionDocument::setCorner(int index,double x,double y) {
  auto row=picture(); auto corners=row.value("corners").toArray();
  if (index<0 || index>=4 || corners.size()!=4 || !bounded(x) || !bounded(y) || x<0 || y<0) return false;
  corners[index]=QJsonArray{x,y}; row["corners"]=corners; return replacePicture(row);
}
bool ProductionDocument::save() {
  if (!m_available || m_busy) return false;
  if (QFileInfo(m_package+"/city").isSymLink()) {
    m_error="Refusing to save through a symlinked source directory"; Q_EMIT changed(); return false;
  }
  m_inputs.clear();
  for (const auto &path:QStringList{"city/scenes.json","city/SceneIndex.js","score.json","manifest.json"}) {
    QFile input(m_package+'/'+path);
    if (QFileInfo(input.fileName()).isSymLink()) {
      m_error="Refusing to replace a symlink: "+path; Q_EMIT changed(); return false;
    }
    if (!input.open(QIODevice::ReadOnly) || input.size()>8*1024*1024) {
      m_error="Could not snapshot "+path+"; source unchanged"; Q_EMIT changed(); return false;
    }
    m_inputs[path]=input.readAll();
  }
  if (m_inputs.value("city/scenes.json")!=m_diskSource) {
    m_error="Artwork source changed on disk; reopen the workbench to reconcile it. Draft retained.";
    Q_EMIT changed(); return false;
  }
  QTemporaryFile candidate(QDir::tempPath()+"/qindaqt-artwork-XXXXXX.json");
  const auto content=bytes(m_scenes);
  if (!candidate.open() || candidate.write(content)!=content.size() || !candidate.flush()) {
    m_error="Could not stage the artwork candidate; source unchanged"; Q_EMIT changed(); return false; }
  candidate.setAutoRemove(false); m_candidatePath=candidate.fileName(); candidate.close();
  m_busy=true; m_error.clear(); Q_EMIT changed();
  m_validation.start("/usr/bin/python3",{m_validator,"--package",m_package,"--candidate",m_candidatePath,"--bundle"});
  m_timeout.start(); return true;
}
void ProductionDocument::finish(bool success,const QString &error) {
  m_timeout.stop(); m_busy=false; m_error=error;
  if (!m_candidatePath.isEmpty()) QFile::remove(m_candidatePath);
  m_candidatePath.clear(); Q_EMIT changed(); Q_EMIT saved(success);
}
