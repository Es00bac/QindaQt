// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <QJsonObject>
#include <QObject>
#include <QStringList>
#include <QVariantList>
namespace QindaQt::Apps::SettingsAppearance {
// User-data editor, not a software installer or Settings1 writer. GUI-thread,
// owns one loader-valid personal copy and saves only beneath the injected user
// theme directory. Installed originals are read-only. Saving/selection are
// distinct: composition refreshes catalogs and offers the copy as a draft.
class ThemeWorkbench final : public QObject {
  Q_OBJECT
  Q_PROPERTY(bool active READ active NOTIFY changed)
  Q_PROPERTY(QString name READ name NOTIFY changed)
  Q_PROPERTY(QString themeId READ themeId NOTIFY changed)
  Q_PROPERTY(QString json READ json NOTIFY changed)
  Q_PROPERTY(QString errorText READ errorText NOTIFY changed)
  Q_PROPERTY(QString savedPath READ savedPath NOTIFY changed)
  Q_PROPERTY(QVariantList colors READ colors NOTIFY changed)
  Q_PROPERTY(QStringList colorRoles READ colorRoles NOTIFY colorRolesChanged)
  Q_PROPERTY(QVariantList surfaces READ surfaces NOTIFY changed)
  Q_PROPERTY(QVariantList motions READ motions NOTIFY changed)
public:
  ThemeWorkbench(QStringList themeDirectories, QString personalDirectory, QObject *parent = nullptr);
  bool active() const { return !m_document.isEmpty(); }
  QString name() const;
  QString themeId() const;
  QString json() const;
  QString errorText() const { return m_error; }
  QString savedPath() const { return m_savedPath; }
  QVariantList colors() const;
  QStringList colorRoles() const;
  QVariantList surfaces() const;
  QVariantList motions() const;
  Q_INVOKABLE bool beginCopy(const QString &sourceId);
  Q_INVOKABLE bool setName(const QString &name);
  Q_INVOKABLE bool setColor(const QString &role, const QString &color);
  Q_INVOKABLE bool setSurface(const QString &surface, const QString &field, const QVariant &value);
  Q_INVOKABLE bool setRadius(const QString &surface, int radius);
  Q_INVOKABLE bool setMotion(const QString &motion, int milliseconds, const QString &easing);
  Q_INVOKABLE bool setJson(const QString &json);
  Q_INVOKABLE bool save();
Q_SIGNALS:
  void colorRolesChanged();
  void changed();
  void saved(const QString &themeId);
private:
  bool accept(QJsonObject document);
  bool fail(const QString &reason);
  QStringList m_directories;
  QString m_personalDirectory, m_error, m_savedPath, m_ownedId;
  QJsonObject m_document;
};
}
