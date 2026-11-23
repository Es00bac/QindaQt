// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "controller_port.h"
#include <QJsonArray>
#include <QVariantList>

namespace QindaQt::Apps::SettingsInput {
class ControllersModel final : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY viewChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY viewChanged)
    Q_PROPERTY(QVariantList controllers READ controllers NOTIFY viewChanged)
    Q_PROPERTY(QString selectedId READ selectedId WRITE select NOTIFY viewChanged)
    Q_PROPERTY(QVariantMap selected READ selected NOTIFY viewChanged)
    Q_PROPERTY(QVariantList buttons READ buttons NOTIFY viewChanged)
    Q_PROPERTY(QString controllerPicture READ controllerPicture NOTIFY viewChanged)
    Q_PROPERTY(QString pageSwitcher READ pageSwitcher NOTIFY viewChanged)
    Q_PROPERTY(QString editPageId READ editPageId WRITE selectPage NOTIFY viewChanged)
    Q_PROPERTY(QVariantList pages READ pages NOTIFY viewChanged)
    Q_PROPERTY(QVariantMap currentPage READ currentPage NOTIFY viewChanged)
    Q_PROPERTY(QVariantList actions READ actions CONSTANT)
    Q_PROPERTY(QString statusText READ statusText NOTIFY viewChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY viewChanged)
public:
    explicit ControllersModel(ControllerPort &port, QObject *parent = nullptr, QString pictureSettingsPath = {});
    bool available() const { return m_available; }
    bool busy() const { return m_busy; }
    QVariantList controllers() const;
    QString selectedId() const { return m_selected; }
    QVariantMap selected() const;
    QVariantList buttons() const;
    QVariantList actions() const;
    QString pageSwitcher() const;
    Q_INVOKABLE bool setPageSwitcher(const QString &button);
    QString editPageId() const;
    Q_INVOKABLE void selectPage(const QString &id);
    QVariantList pages() const;
    QVariantMap currentPage() const;
    Q_INVOKABLE bool saveBinding(const QString &button, const QVariantMap &binding, const QString &controllerId, const QString &pageId, const QVariantMap &expected = {});
    Q_INVOKABLE QString bindingError(const QVariantMap &binding) const;
    Q_INVOKABLE QString bindingSummary(const QVariantMap &binding) const;
    Q_INVOKABLE QVariantMap combination(const QVariantMap &binding) const;
    Q_INVOKABLE bool addPage(const QString &name, const QString &color, bool copyCurrent = true, bool layer = false);
    Q_INVOKABLE bool updatePage(const QString &name, const QString &color, bool layer = false);
    Q_INVOKABLE bool removePage();
    Q_INVOKABLE QString portableKey(int key) const;
    QString statusText() const;
    QString errorText() const { return m_error; }
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void select(const QString &id);
    QString controllerPicture() const { return m_picture; }
    Q_INVOKABLE bool setControllerPicture(const QString &picture);
    Q_INVOKABLE bool setOption(const QString &key, const QVariant &value);
    Q_INVOKABLE bool setBinding(const QString &button, const QString &action);
    Q_INVOKABLE bool setShortcut(const QString &button, int key);
    Q_INVOKABLE void reset();
    Q_INVOKABLE QString sequenceText(int key) const;
    Q_INVOKABLE int sequenceKey(const QString &text) const;
Q_SIGNALS:
    void viewChanged();
    void editCompleted(bool ok);
private:
    bool submit(const QJsonObject &patch);
    bool submitBinding(const QString &button, const QJsonObject &binding);
    void receive(const QJsonObject &snapshot);
    void loadControllerPicture();
    ControllerPort &m_port;
    QJsonArray m_rows;
    QString m_selected, m_error, m_editPage, m_pendingEditPage;
    QString m_pictureSettingsPath, m_picture;
    quint64 m_revision = 0;
    bool m_available = false, m_busy = false, m_steam = false, m_autoSelect = true;
};
} // namespace QindaQt::Apps::SettingsInput
