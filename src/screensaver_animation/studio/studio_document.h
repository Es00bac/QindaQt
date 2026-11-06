// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <qindaqt/screensaver_animation/score.h>
#include <qindaqt/screensaver_runtime/frame_clock.h>
#include <QObject>
class QQuickWindow;
class StudioDocument final : public QObject {
  Q_OBJECT
  Q_PROPERTY(QObject *score READ score CONSTANT)
  Q_PROPERTY(QObject *previousScore READ previousScore CONSTANT)
  Q_PROPERTY(QObject *followingScore READ followingScore CONSTANT)
  Q_PROPERTY(double seconds READ seconds WRITE seek NOTIFY frameChanged)
  Q_PROPERTY(bool playing READ playing WRITE setPlaying NOTIFY changed)
  Q_PROPERTY(bool modified READ modified NOTIFY changed)
  Q_PROPERTY(QString error READ error NOTIFY changed)
  Q_PROPERTY(QString text READ text NOTIFY documentEdited)
  Q_PROPERTY(QStringList shots READ shots NOTIFY documentEdited)
  Q_PROPERTY(QStringList tracks READ tracks NOTIFY shotChanged)
public:
  explicit StudioDocument(const QString &path, QObject *parent = nullptr);
  QObject *score();
  QObject *previousScore();
  QObject *followingScore();
  double seconds() const;
  bool playing() const;
  bool modified() const;
  QString error() const;
  QString text() const;
  QStringList shots() const;
  QStringList tracks() const;
  void attach(QQuickWindow &window);
  Q_INVOKABLE void seek(double seconds);
  Q_INVOKABLE void setPlaying(bool playing);
  Q_INVOKABLE void selectShot(int index);
  Q_INVOKABLE void step(int frames);
  Q_INVOKABLE double value(const QString &track) const;
  Q_INVOKABLE QString trackClock(const QString &track) const;
  Q_INVOKABLE bool key(const QString &track, double value, const QString &easing, const QString &clock={});
  Q_INVOKABLE bool removeKey(const QString &track);
  Q_INVOKABLE bool replaceText(const QString &text);
  Q_INVOKABLE bool save();
Q_SIGNALS:
  void changed();
  void frameChanged();
  void documentEdited();
  void shotChanged();
private:
  bool replaceShot(const QJsonObject &shot);
  void updateReferences();
  QindaQt::Animation::Score m_score;
  QindaQt::Animation::Score m_previous, m_following;
  QindaQt::Screensaver::FrameClock m_clock;
  QString m_path, m_error;
  QByteArray m_saved;
  double m_offset = 0;
  bool m_playing = false, m_modified = false;
};
