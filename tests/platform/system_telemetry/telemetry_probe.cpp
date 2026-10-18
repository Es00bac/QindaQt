// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qindaqt/platform/system_telemetry/system_telemetry.h>
#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTextStream>
#include <QTimer>
using namespace QindaQt::Platform::Telemetry;
int main(int argc, char **argv) {
  QCoreApplication app(argc, argv);
  SystemTelemetry model; int count = 0;
  QObject::connect(&model, &SystemTelemetry::changed, &app, [&] {
    if (!model.readings().contains("cpuUsagePercent")) return;
    QTextStream(stdout) << QJsonDocument(QJsonObject::fromVariantMap(model.readings())).toJson(QJsonDocument::Compact) << '\n';
    if (++count >= 3) app.quit();
  });
  QTimer::singleShot(10000, &app, [&] { app.exit(2); });
  model.start(); return app.exec();
}
