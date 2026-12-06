// SPDX-License-Identifier: GPL-3.0-or-later
#include "prompt_controller.h"
#include <qindaqt/services/keyring_protocol/prompt_metadata.h>
#include <qindaqt/services/keyring_protocol/wire_types.h>
#include <poll.h>
#include <unistd.h>
#include <cstring>
#include <QGuiApplication>
#include <QCommandLineParser>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QTimer>
#include <QElapsedTimer>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <signal.h>

using qindaqt::keyring::service::PromptController;
namespace {
qindaqt::keyring::protocol::PromptMetadata metadataFromPipe() {
    QByteArray frame(qindaqt::keyring::protocol::MaxPromptMetadataBytes + 1,Qt::Uninitialized);
    qsizetype used=0;
    QElapsedTimer deadline; deadline.start();
    while(used<frame.size()) {
        pollfd input{STDIN_FILENO,POLLIN,0};
        const auto remaining=2000-deadline.elapsed();
        if(remaining<=0 || poll(&input,1,static_cast<int>(remaining))<=0) throw std::runtime_error("Missing prompt metadata");
        const auto count=read(STDIN_FILENO,frame.data()+used,static_cast<std::size_t>(frame.size()-used));
        if(count<0) throw std::runtime_error("Invalid prompt metadata");
        if(count==0) break;
        used+=count;
    }
    frame.resize(used);
    return qindaqt::keyring::protocol::decodePromptMetadata(frame);
}
}
int main(int argc,char **argv) {
    struct rlimit core{0,0};
    if (setrlimit(RLIMIT_CORE,&core) != 0 || prctl(PR_SET_DUMPABLE,0) != 0) return 2;
    signal(SIGPIPE,SIG_IGN);
    // AGENT-NOTE: ADR-0467 turned this helper into an ordinary, decorated, movable
    // xdg_toplevel; it is no longer a layer-shell overlay (polkit keeps that role).
    // An inherited QT_WAYLAND_SHELL_INTEGRATION=layer-shell would make Qt build a
    // layer surface without anchors/size, so pin the ordinary shell before Qt starts.
    qputenv("QT_WAYLAND_SHELL_INTEGRATION","xdg-shell");
    QGuiApplication app(argc,argv);
    // AGENT-GUARD: the daemon hands this process one validated Wayland connection
    // (WAYLAND_SOCKET). Offscreen, xcb or any other platform must exit 2 so the
    // request is denied; never fall back to a window on an unvalidated display.
    if (!QGuiApplication::platformName().startsWith(QLatin1String("wayland"))) return 2;
    // The compositor matches this app ID to the window rules and the taskbar entry.
    QGuiApplication::setDesktopFileName(QStringLiteral("qindaqt-keyring-prompt"));
    qInstallMessageHandler([](QtMsgType,const QMessageLogContext &,const QString &) {});
    QCommandLineParser parser;
    parser.addOptions({{"action","Prompt action.","action"},{"collection","Collection identifier.","id"}});
    parser.process(app);
    if (parser.value("action") != "create" && parser.value("action") != "unlock"
        && parser.value("action") != "reveal" && parser.value("action") != "change-password" && parser.value("action") != "confirm-delete") return 2;
    PromptController controller; controller.creation = parser.value("action") == "create";
    controller.changing = parser.value("action") == "change-password";
    controller.revealing = parser.value("action") == "reveal";
    controller.confirming = parser.value("action") == "confirm-delete";
    try { if (!controller.setRequest(parser.value("action"), metadataFromPipe())) return 2; }
    catch (const std::exception &) { return 2; }
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("prompt",&controller);
    engine.loadFromModule("QindaQt.KeyringPrompt","Main");
    if (engine.rootObjects().isEmpty()) return 2;
    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
    if (!window) return 2;
    // Closing the window (title-bar button, compositor close) is a denial; Main.qml
    // routes onClosing to PromptController::cancel.
    window->show();
    window->requestActivate();
    QTimer::singleShot(180000,&controller,&PromptController::cancel);
    return app.exec();
}
