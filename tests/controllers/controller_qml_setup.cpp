// SPDX-License-Identifier: GPL-3.0-or-later
#include "qindaqt/apps/settings_input/controllers_model.h"
#include "qindaqt/controllers/controller_policy.h"
#include <qindaqt/apps/settings_input/input_macros_model.h>
#include <qindaqt/design_tokens/token_facade.h>
#include <qindaqt/design_tokens/accessibility_inputs.h>
#include <qindaqt/themes/theme_loader.h>
#include <QtQuickTest/quicktest.h>
#include <QQmlContext>
#include <QQmlEngine>
#include <QTemporaryDir>
#include <QTimer>
using namespace QindaQt;
class EditorPort final : public Apps::SettingsInput::ControllerPort {
    Q_OBJECT
public:
    Controllers::Profile profile = Controllers::defaultProfile("dualsense");
    Controllers::Profile retro = Controllers::defaultProfile("xbox");
    Controllers::Profile stick = Controllers::defaultProfile("joystick");
    quint64 revision = 1;
    bool online = true;
    void refresh() override {
        if (!online) { Q_EMIT unavailable(); return; }
        QJsonArray stickButtons;
        for (int i = 0; i < 16; ++i) stickButtons.append(QJsonObject{{"id", Controllers::rawButtonId(i)}});
        for (int direction = 0; direction < Controllers::HatDirections; ++direction)
            stickButtons.append(QJsonObject{{"id", Controllers::rawHatId(0, direction)}});
        Q_EMIT snapshotReceived({{"schemaVersion", 2}, {"ready", true}, {"revision", QString::number(revision)},
            {"controllers", QJsonArray{QJsonObject{{"id", "default:dualsense"}, {"name", "DualSense defaults"},
                {"family", "dualsense"}, {"template", true}, {"config", Controllers::profileJson(profile)}},
                QJsonObject{{"id", "pad:retro"}, {"name", "Microsoft X-Box 360 pad"}, {"family", "xbox"},
                    {"buttons", QJsonArray{QJsonObject{{"id", "south"}}, QJsonObject{{"id", "leftshoulder"}}}},
                    {"config", Controllers::profileJson(retro)}},
                QJsonObject{{"id", "pad:stick"}, {"name", "Thrustmaster T.16000M"}, {"family", "joystick"},
                    {"hasLeftStick", true}, {"hasRightStick", false}, {"buttons", stickButtons},
                    {"config", Controllers::profileJson(stick)}}}}});
    }
    void apply(const QString &id, const QJsonObject &patch, quint64 expected) override {
        auto &selected = id == "pad:retro" ? retro : id == "pad:stick" ? stick : profile;
        QString reason;
        const bool ok = expected == revision && Controllers::applyPatch(patch, selected, reason);
        if (ok) ++revision;
        QTimer::singleShot(0, this, [this, ok, reason] { refresh(); Q_EMIT completed(ok, reason); });
    }
    void reset(const QString &, quint64) override { profile = Controllers::defaultProfile("dualsense"); ++revision; refresh(); Q_EMIT completed(true, "ok"); }
};
class MacroEditorPort final : public Apps::SettingsInput::JsonInputPort {
    Q_OBJECT
    QMap<QString, InputActions::Macro> macros;
    quint64 revision = 1;
public:
    bool online = true;
    void refresh() override {
        if (!online) { Q_EMIT unavailable(); return; }
        QJsonArray rows; for (const auto &macro : macros) rows.append(QJsonObject{{"config", InputActions::macroJson(macro)}});
        Q_EMIT snapshotReceived({{"schemaVersion", 1}, {"revision", QString::number(revision)}, {"ready", true}, {"macros", rows}});
    }
    void apply(const QString &id, const QJsonObject &patch, quint64 expected) override {
        InputActions::Macro macro; QString reason;
        const bool ok = expected == revision && InputActions::readMacro(patch.value("config").toObject(), macro, reason) && macro.id == id;
        if (ok) { macros[id] = macro; ++revision; }
        QTimer::singleShot(0, this, [this, ok, reason] { refresh(); Q_EMIT completed(ok, reason); });
    }
    void reset(const QString &id, quint64) override { macros.remove(id); ++revision; refresh(); Q_EMIT completed(true, "ok"); }
};
class ControllerEditorSetup final : public QObject {
    Q_OBJECT
    MacroEditorPort macroPort;
    Apps::SettingsInput::InputMacrosModel macroModel{macroPort};
    EditorPort port;
    QTemporaryDir preferences;
    Apps::SettingsInput::ControllersModel model{port, nullptr, preferences.filePath("controller-pictures.ini")};
public Q_SLOTS:
    void setOnline(bool online) {
        port.online = online; macroPort.online = online;
        if (online) { port.refresh(); macroPort.refresh(); }
        else { Q_EMIT port.unavailable(); Q_EMIT macroPort.unavailable(); }
    }
    void qmlEngineAvailable(QQmlEngine *engine) {
        auto *tokens = engine->singletonInstance<DesignTokens::TokenFacade *>("QindaQt.Tokens", "Tokens");
        const auto theme = Themes::ThemeLoader::fromFile("/usr/share/qindaqt/themes/qinda-dark.json");
        QString error;
        if (!tokens || !theme.ok || !tokens->publish(theme.theme, {}, &error)) qFatal("Cannot initialize installed QST theme for controller editor fixture");
        engine->rootContext()->setContextProperty("testBackend", this);
        engine->rootContext()->setContextProperty("testImageDir", qEnvironmentVariable("QINDAQT_EDITOR_IMAGES"));
        engine->rootContext()->setContextProperty("testControllers", &model);
        engine->rootContext()->setContextProperty("testMacros", &macroModel);
        macroPort.refresh(); port.refresh();
    }
};
QUICK_TEST_MAIN_WITH_SETUP(controller_editor, ControllerEditorSetup)
#include "controller_qml_setup.moc"
