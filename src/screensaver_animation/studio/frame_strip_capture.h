// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QObject>
#include <QPointer>
#include <QVector>
#include <QElapsedTimer>
#include <QJsonArray>
class QQuickItem;
class StudioDocument;
// Offline review export; never linked into an installed saver/greeter. Borrows
// document/item for the operation and bounds both the frame and output budgets.
class FrameStripCapture final : public QObject {
  Q_OBJECT
public:
  FrameStripCapture(StudioDocument &document, QQuickItem &frame, QObject *parent = nullptr);
  bool start(const QString &directory, const QString &frameNumbers, QString *error);
Q_SIGNALS:
  void finished(bool success);
private:
  void next();
  void waitForArtwork();
  StudioDocument &m_document;
  QPointer<QQuickItem> m_frame;
  QString m_directory;
  QVector<int> m_frames;
  qsizetype m_index = 0;
  QElapsedTimer m_readyWait;
  QJsonArray m_evidence;
};
