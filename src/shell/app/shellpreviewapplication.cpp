// SPDX-License-Identifier: GPL-3.0-or-later
#include "shellpreviewapplication.h"

#include "../common/catalogpaths.h"
#include "../common/shelltokenpublisher.h"
#include "../common/shelliconconfiguration.h"
#include "screenshotcapture.h"
#include "capturegeometry.h"

#include "qindaqt/shell/icons/icon_runtime.h"

#include <QCoreApplication>
#include <QDebug>
#include <QGuiApplication>
#include <QDir>
#include <QUrl>
#include <QProcessEnvironment>
#include <QQmlContext>
#include <QQuickWindow>
#include <QScreen>
#include <QTextStream>

namespace QindaQt::Shell {

ShellPreviewApplication::ShellPreviewApplication(QGuiApplication &application)
    : m_application(application)
{
    connect(&m_engine, &QQmlApplicationEngine::objectCreationFailed, &m_application, [] {
        QCoreApplication::exit(3);
    });
}

ShellPreviewApplication::~ShellPreviewApplication() = default;

int ShellPreviewApplication::run()
{
    const PreviewOptionsResult result = parsePreviewOptions(m_application);
    if (!result.options.has_value()) {
        qCritical().noquote() << result.error;
        return 2;
    }
    const PreviewOptions &options = *result.options;
    if (!options.listOnly) {
        // AGENT-GUARD: Main creates a visible QML window. Reject native backing
        // geometry before loadFromModule, not after its first rendered frame.
        // The preview starts on the primary screen; capture rechecks actual
        // window geometry/effective DPR in case it changes before readback.
        const QScreen *screen = QGuiApplication::primaryScreen();
        if (screen == nullptr
            || !CaptureGeometry::physicalSize(QSize(options.width, options.height),
                                              screen->devicePixelRatio())) {
            qCritical() << "Preview native geometry exceeds the bounded image contract";
            return 2;
        }
    }

    QString error;
    if (!loadCatalogs(options, &error)) {
        qCritical().noquote() << error;
        return 2;
    }
    if (options.listOnly) {
        printCatalog();
        return 0;
    }
    m_tokenPublisher =
        std::make_unique<ShellTokenPublisher>(m_engine, m_themes, this);
    connect(m_tokenPublisher.get(), &ShellTokenPublisher::publicationFailed,
            &m_application, [](const QString &message) {
                qCritical().noquote()
                    << "QindaQt shell preview token publication failed:" << message;
                QCoreApplication::exit(4);
            });
    {
        // The production shell feeds these from confirmed Settings1 values;
        // the preview takes them from the command line (ADR-0458).
        DesignTokens::AccessibilityInputs inputs;
        inputs.basePointSize = options.pointSize;
        inputs.textScale = options.textScale;
        m_tokenPublisher->setAccessibilityInputs(inputs);
    }
    if (!m_tokenPublisher->start(&error)) {
        qCritical().noquote()
            << "QindaQt shell preview token publication failed:" << error;
        return 4;
    }
    if (!initializeIcons(&error)) {
        qCritical().noquote()
            << "QindaQt shell preview icon installation failed:" << error;
        return 4;
    }
    if (!loadWindow(options)) {
        return 3;
    }
    if (options.capturesScreenshot()) {
        startCapture(options);
    }
    return m_application.exec();
}

bool ShellPreviewApplication::loadCatalogs(const PreviewOptions &options, QString *error)
{
    const QString profileDirectory = resolveCatalogDataDirectory(options.profileDirectory,
                                                                 "QINDAQT_PROFILE_DIR",
                                                                 QINDAQT_SOURCE_PROFILE_DIR,
                                                                 QStringLiteral("qindaqt/profiles"));
    const QString themeDirectory = resolveCatalogDataDirectory(options.themeDirectory,
                                                               "QINDAQT_THEME_DIR",
                                                               QINDAQT_SOURCE_THEME_DIR,
                                                               QStringLiteral("qindaqt/themes"));
    if (!m_profiles.loadDirectory(profileDirectory, error)) {
        return false;
    }
    if (!m_themes.loadDirectory(themeDirectory, error)) {
        return false;
    }
    if (!m_profiles.selectById(options.profileId)) {
        *error = QStringLiteral("Unknown profile: %1").arg(options.profileId);
        return false;
    }

    const QString requestedTheme = !options.themeId.isEmpty()
        ? options.themeId
        : m_profiles.current().value(QStringLiteral("defaultTheme")).toString();
    if (!m_themes.selectById(requestedTheme)) {
        *error = QStringLiteral("Unknown theme: %1").arg(requestedTheme);
        return false;
    }
    m_dataRoots = ShellIconConfiguration::dataRoots(
        QProcessEnvironment::systemEnvironment(), QDir::homePath());
    return true;
}

bool ShellPreviewApplication::initializeIcons(QString *error)
{
    QString themeName;
    if (!ShellIconConfiguration::selectedThemeName(m_themes, &themeName, error)) {
        return false;
    }
    if (Icons::IconRuntime::install(
        m_engine,
        Icons::IconRuntime::freedesktopIconRoots(
            m_dataRoots.dataHome, m_dataRoots.dataDirectories),
        {themeName})) {
        return true;
    }
    if (error != nullptr) {
        *error = QStringLiteral(
            "QindaQt shell preview icon runtime was already installed");
    }
    return false;
}

void ShellPreviewApplication::printCatalog() const
{
    QTextStream output(stdout);
    output << "Profiles:\n";
    for (const auto &profile : m_profiles.profiles()) {
        output << "  " << profile.id << " - " << profile.name << '\n';
    }
    output << "Themes:\n";
    for (const auto &theme : m_themes.themes()) {
        output << "  " << theme.id << " - " << theme.name << '\n';
    }
}

bool ShellPreviewApplication::loadWindow(const PreviewOptions &options)
{
    m_engine.rootContext()->setContextProperty(QStringLiteral("profileCatalog"), &m_profiles);
    m_engine.rootContext()->setContextProperty(QStringLiteral("themeCatalog"), &m_themes);
    m_engine.rootContext()->setContextProperty(QStringLiteral("requestedPreviewWidth"), options.width);
    m_engine.rootContext()->setContextProperty(QStringLiteral("requestedPreviewHeight"), options.height);
    const QString wallpaperDir = resolveCatalogDataDirectory(
        QString(), "QINDAQT_WALLPAPER_DIR", QINDAQT_SOURCE_WALLPAPER_DIR,
        QStringLiteral("qindaqt/wallpapers"));
    m_engine.rootContext()->setContextProperty(
        QStringLiteral("wallpaperDirectoryUrl"), QUrl::fromLocalFile(wallpaperDir).toString());
    m_engine.loadFromModule(QStringLiteral("QindaQt.Shell"), QStringLiteral("Main"));
    return !m_engine.rootObjects().isEmpty();
}

void ShellPreviewApplication::startCapture(const PreviewOptions &options)
{
    auto *window = qobject_cast<QQuickWindow *>(m_engine.rootObjects().constFirst());
    if (window == nullptr) {
        qCritical() << "Shell preview root object is not a QQuickWindow";
        QCoreApplication::exit(3);
        return;
    }

    m_capture = std::make_unique<ScreenshotCapture>(options.screenshotPath,
                                                    QSize(options.width, options.height),
                                                    this);
    connect(m_capture.get(), &ScreenshotCapture::finished, &m_application,
            [](bool succeeded, const QString &message) {
                if (succeeded) {
                    qInfo().noquote() << "Saved screenshot:" << message;
                } else {
                    qCritical().noquote() << message;
                }
                QCoreApplication::exit(succeeded ? 0 : 4);
            });
    m_capture->start(*window);
}

} // namespace QindaQt::Shell
