// SPDX-License-Identifier: GPL-3.0-or-later
#include "voice_console_model.h"

#include <qindaqt/services/voice_client/qt_voice_transport.h>
#include <qindaqt/services/voice_client/voice_client.h>
#include <qindaqt/services/settings_client/qt_settings_transport.h>
#include <qindaqt/services/settings_client/settings_client.h>
#include <qindaqt/services/voice_preferences/voice_input_preference_gate.h>
#include <qindaqt/services/voice_protocol/voice_settings_keys.h>

#include <QCommandLineParser>
#include <QDBusConnection>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <qindaqt/app_appearance/application_token_session.h>
#include <QQmlContext>

#include <cstdio>

int main(int argc, char **argv)
{
    QGuiApplication application(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("qindaqt-voice"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("Voice"));
    QCoreApplication::setOrganizationName(QStringLiteral("QindaQt"));
    QCoreApplication::setApplicationVersion(QStringLiteral("0.1.0"));
    QGuiApplication::setDesktopFileName(QStringLiteral("org.qindaqt.Voice"));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("QindaQt voice dictation console (GPL-3.0-or-later)"));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.process(application);
    if (!parser.positionalArguments().isEmpty()) {
        std::fprintf(stderr, "qindaqt-voice: this application takes no arguments\n");
        return 2;
    }

    // AGENT-CONTRACT: the transport is the only D-Bus in this process. The
    // model and QML see the client's bounded projection and nothing else.
    QindaQt::Services::SettingsClient::QtSettingsTransport preferenceTransport(
        QDBusConnection::sessionBus());
    QindaQt::Services::SettingsClient::SettingsClient preferenceClient(
        preferenceTransport,
        {QString::fromLatin1(QindaQt::Services::Voice::kVoiceInputSettingsKey)});
    QindaQt::Services::VoicePreferences::VoiceInputPreferenceGate inputGate(
        preferenceClient);
    QindaQt::Services::Voice::QtVoiceTransport transport(QDBusConnection::sessionBus());
    QindaQt::Services::Voice::VoiceClient client(&transport);
    QindaQt::Apps::Voice::VoiceConsoleModel model(client);

    QQmlApplicationEngine engine;
    // AGENT-CONTRACT (ADR-0460): publish the desktop's QST tokens into this
    // engine before any QML loads so QindaQtTheme {} follows Settings theme, font
    // and text scale. Must outlive the engine's windows; never writes settings.
    QindaQt::AppAppearance::ApplicationTokenSession tokenSession(engine);
    // AGENT-GUARD: the singleton is registered before the module is loaded and
    // is owned by this scope, not by QML. Letting QML own it would destroy the
    // model while the client is still delivering a completion.
    qmlRegisterSingletonInstance("QindaQt.Voice", 1, 0, "VoiceConsole", &model);
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &application,
        [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("QindaQt.VoiceConsole", "Main");
    if (engine.rootObjects().isEmpty()) {
        std::fprintf(stderr, "qindaqt-voice: the console window could not be created\n");
        return 1;
    }

    QObject::connect(&inputGate,
                     &QindaQt::Services::VoicePreferences::VoiceInputPreferenceGate::allowedChanged,
                     &application, [&client](bool allowed) {
                         if (allowed) {
                             client.start();
                         } else {
                             client.stop();
                         }
                     });
    QObject::connect(&model, &QindaQt::Apps::Voice::VoiceConsoleModel::connectionRetryRequested,
                     &application, [&client, &inputGate] {
                         if (inputGate.allowed()) {
                             client.stop();
                             client.start();
                         }
                     });
    QString settingsError;
    if (!preferenceClient.start(&settingsError)) {
        std::fprintf(stderr, "qindaqt-voice: voice preferences unavailable: %s\n",
                     qPrintable(settingsError));
    }
    if (inputGate.allowed()) {
        client.start();
    }
    return application.exec();
}
