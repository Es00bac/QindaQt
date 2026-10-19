// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <QJsonObject>
#include <QObject>
#include <QUrl>
#include <QVariantMap>
#include <memory>

namespace QindaQt::Animation {
// Passive, GUI-thread score reader/evaluator. The host owns time. Documents are
// bounded local data, never scripts, URLs to media, processes, or clock owners.
// Invalid replacements retain the last valid score and expose an error.
class Score : public QObject {
  Q_OBJECT
  Q_PROPERTY(QUrl source READ source WRITE setSource NOTIFY sourceChanged)
  Q_PROPERTY(double seconds READ seconds WRITE setSeconds NOTIFY frameChanged)
  Q_PROPERTY(QString setting READ setting WRITE setSetting NOTIFY frameChanged)
  Q_PROPERTY(double duration READ duration NOTIFY frameChanged)
  Q_PROPERTY(double localSeconds READ localSeconds NOTIFY frameChanged)
  Q_PROPERTY(int shotIndex READ shotIndex NOTIFY frameChanged)
  Q_PROPERTY(QVariantMap shot READ shot NOTIFY frameChanged)
  Q_PROPERTY(QVariantMap upcomingShot READ upcomingShot NOTIFY frameChanged)
  Q_PROPERTY(QVariantMap pose READ pose NOTIFY frameChanged)
  Q_PROPERTY(QString error READ error NOTIFY documentChanged)
  Q_PROPERTY(bool valid READ valid NOTIFY documentChanged)
public:
  explicit Score(QObject *parent = nullptr);
  ~Score() override;
  QUrl source() const;
  void setSource(const QUrl &source);
  double seconds() const;
  void setSeconds(double seconds);
  QString setting() const;
  void setSetting(const QString &setting);
  double duration() const;
  double localSeconds() const;
  int shotIndex() const;
  QVariantMap shot() const;
  // First following cut with a different scene/layout, wrapping within the
  // selected setting. Empty when the entire edit uses one asset. No I/O.
  QVariantMap upcomingShot() const;
  QVariantMap pose() const;
  // Nonmutating current-cut query for coherent drawing inspection. The named
  // clock must be continuous and strictly monotone without held intervals.
  // Outside its keyed range, missing/ambiguous clocks and nonfinite input
  // return an empty map. No signals, persistence, I/O or playhead changes.
  Q_INVOKABLE QVariantMap poseAtTrackValue(const QString &track, double value) const;
  QString error() const;
  bool valid() const;
  // Native authoring seam; does not persist. Validation is atomic and shared
  // with the studio, so editing cannot introduce a runtime-only interpretation.
  bool replaceDocument(const QJsonObject &document);
  QJsonObject document() const;
  Q_INVOKABLE void reload();
Q_SIGNALS:
  void sourceChanged();
  void documentChanged();
  void frameChanged();
private:
  void evaluate();
  class Private;
  std::unique_ptr<Private> d;
};
void registerTypes();
}
