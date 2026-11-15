// SPDX-License-Identifier: GPL-3.0-or-later
// Real-item render of the Qind Qompany plate dressing (ADR-0455).
//
// The scenes under review/ assemble the shell's plate components (PanelPlate,
// PanelPlateSeams, AppletChipPlate, ClockTape, WorkspaceRungs) over the REAL
// QindaQt.Controls items and the REAL published theme tokens. The full
// PanelContent is not loaded: it needs the whole shell runtime, so chips here
// are placeholders around the real plates. Two jobs:
//   * pixel assertions on the painted plate (always run);
//   * review PNGs, written only when QINDAQT_REVIEW_DIR is set. The scale of
//     a run is QT_SCALE_FACTOR (ctest registers the 1x, 2x and 4x runs).
#include "qindaqt/design_tokens/token_facade.h"
#include "qindaqt/themes/theme_loader.h"

#include <QDir>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QEventLoop>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQmlExtensionPlugin>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTimer>
#include <QtTest>

#include <memory>

Q_IMPORT_QML_PLUGIN(QindaQt_Shell_DesktopControlsPlugin)
Q_IMPORT_QML_PLUGIN(QindaQt_Shell_IconsPlugin)

using namespace QindaQt;

namespace {

// One engine, one theme, one scene in one offscreen window.
struct Scene {
    std::unique_ptr<QQmlEngine> engine;
    std::unique_ptr<QObject> root;
    std::unique_ptr<QQuickWindow> window;
    QQuickItem *item = nullptr;
    QString error;

    bool load(const QString &themeId, const QString &sceneName, const QVariantMap &properties = {})
    {
        engine = std::make_unique<QQmlEngine>();
        engine->addImportPath(QStringLiteral(QINDAQT_DESKTOP_CONTROLS_QML_IMPORT_PATH));
        QQmlComponent registration(engine.get());
        registration.setData(R"qml(
            import QtQuick
            import QindaQt.Tokens 1.0
            QtObject { property int revision: Tokens.qstRevision }
        )qml", QUrl(QStringLiteral("inline:plate-review-token-registration.qml")));
        if (registration.status() == QQmlComponent::Loading) {
            QEventLoop loop;
            QTimer::singleShot(5000, &loop, &QEventLoop::quit);
            QObject::connect(&registration, &QQmlComponent::statusChanged, &loop,
                             [&loop](QQmlComponent::Status status) {
                                 if (status != QQmlComponent::Loading)
                                     loop.quit();
                             });
            loop.exec();
        }
        std::unique_ptr<QObject> registrationObject(registration.isReady() ? registration.create()
                                                                           : nullptr);
        auto *facade = engine->singletonInstance<DesignTokens::TokenFacade *>(
            "QindaQt.Tokens", "Tokens");
        const auto loaded = Themes::ThemeLoader::fromFile(
            QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes/%1.json").arg(themeId));
        QString publishError;
        if (registrationObject == nullptr || facade == nullptr || !loaded.ok
            || !facade->publish(loaded.theme, {}, &publishError)) {
            error = QStringLiteral("token publication failed for %1: %2").arg(themeId, publishError);
            return false;
        }
        QQmlComponent component(engine.get(),
            QUrl::fromLocalFile(QStringLiteral(QINDAQT_SOURCE_DIR
                                               "/tests/shell/desktop_controls/review/%1.qml")
                                    .arg(sceneName)));
        root.reset(component.createWithInitialProperties(properties));
        if (!root) {
            error = component.errorString();
            return false;
        }
        item = qobject_cast<QQuickItem *>(root.get());
        if (item == nullptr) {
            error = QStringLiteral("scene root is not an item");
            return false;
        }
        window = std::make_unique<QQuickWindow>();
        window->setGeometry(0, 0, qCeil(item->width()), qCeil(item->height()));
        item->setParentItem(window->contentItem());
        window->show();
        return true;
    }

    QImage grab()
    {
        QTest::qWait(60);
        return window->grabWindow();
    }
};

QString reviewDirectory()
{
    return qEnvironmentVariable("QINDAQT_REVIEW_DIR");
}

int scaleFactor()
{
    return qMax(1, qRound(qEnvironmentVariable("QT_SCALE_FACTOR", QStringLiteral("1")).toDouble()));
}

bool near(const QColor &actual, const QColor &expected, int tolerance = 3)
{
    return qAbs(actual.red() - expected.red()) <= tolerance
        && qAbs(actual.green() - expected.green()) <= tolerance
        && qAbs(actual.blue() - expected.blue()) <= tolerance;
}

} // namespace

class ShellPlateReviewTests final : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void ledgerPaintsEnamelStripeAndCutCorners();
    void rungsAndTapePaintTheirStates();
    void writeReviewImages();

private:
    bool save(const QImage &image, const QString &name)
    {
        QDir().mkpath(reviewDirectory());
        return image.save(reviewDirectory() + QLatin1Char('/') + name);
    }
};

void ShellPlateReviewTests::ledgerPaintsEnamelStripeAndCutCorners()
{
    if (scaleFactor() != 1)
        QSKIP("pixel assertions use exact 1x coordinates; other scales only dump review PNGs");
    Scene scene;
    QVERIFY2(scene.load(QStringLiteral("qind-qompany"), QStringLiteral("LedgerScene")),
             qPrintable(scene.error));
    const QImage image = scene.grab();
    const qreal scale = image.devicePixelRatio();
    QVERIFY(image.width() >= 1280);
    const auto pixel = [&](QQuickItem *item, qreal x, qreal y) {
        const QPointF point = item->mapToScene(QPointF(x, y)) * scale;
        return image.pixelColor(point.toPoint());
    };
    const QColor panelFill = scene.item->property("panelFill").value<QColor>();
    const QColor chosenFill = scene.item->property("chosenFill").value<QColor>();
    const QColor accent = scene.item->property("accent").value<QColor>();
    auto *chosen = scene.item->property("chosenChip").value<QQuickItem *>();
    auto *rest = scene.item->property("restChip").value<QQuickItem *>();
    QVERIFY(chosen != nullptr && rest != nullptr);

    // Opaque enamel: a blank spot of the panel is exactly the raised token.
    const QPointF blank = QPointF(450, 14) * scale;
    QVERIFY2(near(image.pixelColor(blank.toPoint()), panelFill),
             qPrintable(image.pixelColor(blank.toPoint()).name()));
    // The chosen chip: marigold stripe on its LEFT edge, lifted plate fill.
    QVERIFY2(near(pixel(chosen, 1.5, chosen->height() / 2), accent),
             qPrintable(pixel(chosen, 1.5, chosen->height() / 2).name()));
    QVERIFY2(near(pixel(chosen, 5.5, 12), chosenFill),
             qPrintable(pixel(chosen, 5.5, 12).name()));
    // Issued corners are cut: the top-left corner pixel shows the panel, not the plate.
    QVERIFY2(!near(pixel(chosen, 0.5, 0.5), chosenFill) && !near(pixel(chosen, 0.5, 0.5), accent),
             qPrintable(pixel(chosen, 0.5, 0.5).name()));
    // A chip at rest has no background: its centre-left edge is plain panel.
    QVERIFY(near(pixel(rest, 1.5, rest->height() / 2), panelFill));
}

void ShellPlateReviewTests::rungsAndTapePaintTheirStates()
{
    if (scaleFactor() != 1)
        QSKIP("pixel assertions use exact 1x coordinates; other scales only dump review PNGs");
    Scene scene;
    QVERIFY2(scene.load(QStringLiteral("qind-qompany"), QStringLiteral("RungsScene")),
             qPrintable(scene.error));
    const QImage image = scene.grab();
    const qreal scale = image.devicePixelRatio();
    QList<QQuickItem *> rungs;
    const auto collect = [&rungs](auto &&self, QQuickItem *current) -> void {
        if (current->objectName() == QStringLiteral("workspaceRung"))
            rungs.append(current);
        for (QQuickItem *child : current->childItems())
            self(self, child);
    };
    collect(collect, scene.item);
    QCOMPARE(rungs.size(), 8); // four vertical, four horizontal
    // The vertical ladder lists the current (second) rung first by width.
    QVERIFY(rungs.at(1)->width() > rungs.at(0)->width());
    const auto center = [&](QQuickItem *rung) {
        const QPointF point = rung->mapToScene(QPointF(4, 7)) * scale;
        return image.pixelColor(point.toPoint());
    };
    QVERIFY(center(rungs.at(1)) != center(rungs.at(0)));
    QVERIFY(near(center(rungs.at(1)), QColor(QStringLiteral("#F6BE4A")), 6));
}

void ShellPlateReviewTests::writeReviewImages()
{
    if (reviewDirectory().isEmpty())
        QSKIP("QINDAQT_REVIEW_DIR is not set; review PNGs are written only on request");
    const int scale = scaleFactor();
    const auto dump = [&](const QString &theme, const QString &sceneName, const QString &file,
                          const QVariantMap &properties = {}) {
        Scene scene;
        QVERIFY2(scene.load(theme, sceneName, properties), qPrintable(scene.error));
        QVERIFY2(save(scene.grab(), file), qPrintable(file));
    };
    if (scale == 1) {
        dump(QStringLiteral("qind-qompany"), QStringLiteral("LedgerScene"),
             QStringLiteral("shell-ledger-dark-1x.png"));
        dump(QStringLiteral("qind-qompany"), QStringLiteral("RailScene"),
             QStringLiteral("shell-rail-dark-1x.png"));
    } else if (scale == 2) {
        dump(QStringLiteral("qind-qompany"), QStringLiteral("LedgerScene"),
             QStringLiteral("shell-ledger-dark-2x.png"));
        dump(QStringLiteral("qind-qompany-seawall"), QStringLiteral("LedgerScene"),
             QStringLiteral("shell-ledger-light-2x.png"));
        dump(QStringLiteral("qind-qompany"), QStringLiteral("RailScene"),
             QStringLiteral("shell-rail-dark-2x.png"));
        dump(QStringLiteral("qind-qompany-seawall"), QStringLiteral("RailScene"),
             QStringLiteral("shell-rail-light-2x.png"));
        dump(QStringLiteral("qinda-dark"), QStringLiteral("LedgerScene"),
             QStringLiteral("shell-plate-off-2x.png"), {{QStringLiteral("plate"), false}});
    } else if (scale == 4) {
        // Dark and light tape side by side.
        Scene dark;
        Scene light;
        QVERIFY2(dark.load(QStringLiteral("qind-qompany"), QStringLiteral("ClockScene")),
                 qPrintable(dark.error));
        QVERIFY2(light.load(QStringLiteral("qind-qompany-seawall"), QStringLiteral("ClockScene")),
                 qPrintable(light.error));
        const QImage first = dark.grab();
        const QImage second = light.grab();
        QImage combined(first.width() + second.width(), qMax(first.height(), second.height()),
                        QImage::Format_ARGB32_Premultiplied);
        combined.fill(Qt::black);
        QPainter painter(&combined);
        painter.drawImage(0, 0, first);
        painter.drawImage(first.width(), 0, second);
        painter.end();
        QVERIFY(save(combined, QStringLiteral("shell-clock-tape-4x.png")));
        dump(QStringLiteral("qind-qompany"), QStringLiteral("RungsScene"),
             QStringLiteral("shell-rungs-4x.png"));
    }
}

QTEST_MAIN(ShellPlateReviewTests)
#include "tst_shell_plate_review.moc"
