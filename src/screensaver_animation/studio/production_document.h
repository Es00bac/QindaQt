// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QProcess>
#include <QTimer>
#include <QVariantMap>
// Noninstalled, GUI-thread local authoring document. Mutations are in memory;
// only save invokes the repository's fixed validator, then atomically replaces
// each known source/derived file. No service authority or image mutation.
class ProductionDocument final : public QObject {
  Q_OBJECT
  Q_PROPERTY(bool available READ available CONSTANT)
  Q_PROPERTY(bool modified READ modified NOTIFY changed)
  Q_PROPERTY(bool busy READ busy NOTIFY changed)
  Q_PROPERTY(QString error READ error NOTIFY changed)
  Q_PROPERTY(QVariantMap assets READ assets NOTIFY assetsChanged)
  Q_PROPERTY(QString selection READ selection NOTIFY selectionChanged)
  Q_PROPERTY(QStringList performers READ performers NOTIFY selectionChanged)
  Q_PROPERTY(int performer READ performer WRITE setPerformer NOTIFY selectionChanged)
  Q_PROPERTY(QVariantList drawings READ drawings NOTIFY changed)
  Q_PROPERTY(QVariantList sheet READ sheet NOTIFY changed)
  Q_PROPERTY(QVariantList corners READ corners NOTIFY changed)
  Q_PROPERTY(QVariantMap placement READ placement NOTIFY changed)
  Q_PROPERTY(QVariantMap channels READ channels NOTIFY changed)
  Q_PROPERTY(int durationFrames READ durationFrames NOTIFY selectionChanged)
public:
  explicit ProductionDocument(QString package, QString validator, QObject *parent=nullptr);
  ~ProductionDocument() override;
  bool available() const; bool modified() const; bool busy() const; QString error() const;
  QVariantMap assets() const; QString selection() const; QStringList performers() const;
  int performer() const; void setPerformer(int value); int durationFrames() const;
  QVariantList drawings() const; QVariantList sheet() const; QVariantList corners() const;
  QVariantMap placement() const;
  QVariantMap channels() const;
  Q_INVOKABLE void select(const QString &scene, const QString &layout);
  Q_INVOKABLE bool expose(int frame, int drawing);
  Q_INVOKABLE bool removeExposure(int frame);
  Q_INVOKABLE bool registerDrawing(int drawing, double x, double y, double scale);
  Q_INVOKABLE bool place(double x, double y, double scale, bool front);
  Q_INVOKABLE bool orient(double degrees);
  Q_INVOKABLE bool bindMotion(const QString &field, const QString &track);
  Q_INVOKABLE bool setCorner(int index, double x, double y);
  Q_INVOKABLE bool save();
Q_SIGNALS:
  void changed(); void selectionChanged(); void assetsChanged(); void saved(bool success);
private:
  QJsonObject picture() const; QJsonObject actor() const;
  bool replacePicture(const QJsonObject &value); bool replaceActor(const QJsonObject &value);
  void finish(bool success, const QString &error={});
  QString m_package,m_validator,m_error,m_scene,m_layout,m_candidatePath;
  QJsonArray m_scenes;
  QByteArray m_saved;
  QByteArray m_diskSource;
  QMap<QString,QByteArray> m_inputs;
  QProcess m_validation;
  QTimer m_timeout;
  int m_sceneIndex=-1,m_layoutIndex=-1,m_performer=0;
  bool m_available=false,m_busy=false;
};
