// SPDX-License-Identifier: GPL-3.0-or-later
// Quick launch hover in a panel: the pointer pin's icon blooms above its
// neighbours and the bar grows a name tab beside it (QuickLaunchHover.qml,
// QuickLaunchNameTab.qml, QuickLaunchTabBody.qml, QuickLaunchKeycap.qml).
//
// The applet is hosted in a window shaped like the panel it would sit in, so
// the tab window's placement is checked against real panel geometry. Pointer
// motion is delivered with QTest::mouseMove, as the existing tooltip test
// does. QINDAQT_REVIEW_DIR makes writeReviewImages save composite PNGs (panel
// window plus tab window) of the three review themes at 10 pt and 15 pt.
#include "desktop_controls_test_support.h"

#include "qindaqt/design_tokens/accessibility_inputs.h"
#include "qindaqt/design_tokens/token_facade.h"
#include "qindaqt/shell/desktop_controls/quick_launch_controller.h"
#include "qindaqt/themes/theme_loader.h"

#include <QDir>
#include <QEventLoop>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTimer>
#include <QtMath>
#include <QtTest>

#include <memory>

using namespace QindaQt;
using namespace QindaQt::Shell::DesktopControls;
using namespace QindaQt::Tests::DesktopControls;

namespace {

struct Options {
    QString theme = QStringLiteral("qinda-dark");
    double pointSize = 10.0;
    bool reducedMotion = false;
    QString edge = QStringLiteral("left");
    bool plate = false;
    bool dockMode = false;
    // Provide the edge and plate facts through a fake PanelContent parent
    // instead of the applet's own properties.
    bool fakePanelHost = false;
};

constexpr int kPanelThickness = 48;

bool waitReady(QQmlComponent &component)
{
    if (component.status() == QQmlComponent::Loading) {
        QEventLoop loop;
        QTimer::singleShot(5000, &loop, &QEventLoop::quit);
        QObject::connect(&component, &QQmlComponent::statusChanged, &loop,
                         [&loop](QQmlComponent::Status status) {
                             if (status != QQmlComponent::Loading)
                                 loop.quit();
                         });
        loop.exec();
    }
    return component.isReady();
}

// One quick-launch strip in a window shaped like its panel, in `theme`.
struct HoverHost {
    std::unique_ptr<QQmlEngine> engine;
    std::unique_ptr<QObject> registration;
    std::unique_ptr<QObject> backdrop;
    std::unique_ptr<QObject> root;
    std::unique_ptr<QQuickWindow> window;
    QQuickItem *item = nullptr;
    bool vertical = true;
    Options options;
    QString error;

    bool create(QObject *access, const Options &requested)
    {
        options = requested;
        vertical = options.edge == QLatin1String("left") || options.edge == QLatin1String("right");
        engine = std::make_unique<QQmlEngine>();
        engine->addImportPath(QStringLiteral(QINDAQT_DESKTOP_CONTROLS_QML_IMPORT_PATH));
        QQmlComponent registrationComponent(engine.get());
        registrationComponent.setData(R"qml(
            import QtQuick
            import QindaQt.Tokens 1.0
            QtObject { property int revision: Tokens.qstRevision }
        )qml", QUrl(QStringLiteral("inline:quick-launch-hover-token-registration.qml")));
        if (!waitReady(registrationComponent)) {
            error = registrationComponent.errorString();
            return false;
        }
        registration.reset(registrationComponent.create());
        auto *facade = engine->singletonInstance<DesignTokens::TokenFacade *>(
            "QindaQt.Tokens", "Tokens");
        const auto loaded = Themes::ThemeLoader::fromFile(
            QStringLiteral(QINDAQT_SOURCE_DIR "/data/themes/%1.json").arg(options.theme));
        DesignTokens::AccessibilityInputs inputs;
        inputs.basePointSize = options.pointSize;
        inputs.reducedMotion = options.reducedMotion;
        QString publishError;
        if (facade == nullptr || !loaded.ok || !facade->publish(loaded.theme, inputs, &publishError)) {
            error = QStringLiteral("token publication failed: %1").arg(publishError);
            return false;
        }

        // The panel: its bar plate (or round material) behind the strip.
        const int thickness = qRound(kPanelThickness * qMax(1.0, options.pointSize / 10.0));
        const int length = 360;
        QQmlComponent backdropComponent(
            engine.get(),
            QUrl::fromLocalFile(QStringLiteral(
                QINDAQT_SOURCE_DIR "/tests/shell/desktop_controls/review/QuickLaunchHoverBackdrop.qml")));
        if (!waitReady(backdropComponent)) {
            error = backdropComponent.errorString();
            return false;
        }
        backdrop.reset(backdropComponent.createWithInitialProperties(
            {{QStringLiteral("plate"), options.plate}, {QStringLiteral("edge"), options.edge}}));
        auto *backdropItem = qobject_cast<QQuickItem *>(backdrop.get());

        QQmlComponent component(engine.get());
        component.loadFromModule(QStringLiteral("QindaQt.Shell.DesktopControls"),
                                 QStringLiteral("QuickLaunchApplet"));
        if (!waitReady(component)) {
            error = component.errorString();
            return false;
        }
        QVariantMap properties{{QStringLiteral("access"), QVariant::fromValue(access)},
                               {QStringLiteral("vertical"), vertical},
                               {QStringLiteral("dockMode"), options.dockMode},
                               {QStringLiteral("reducedMotion"), options.reducedMotion}};
        if (!options.fakePanelHost) {
            properties.insert(QStringLiteral("panelEdge"), options.edge);
            properties.insert(QStringLiteral("plateMode"), options.plate);
        }
        root.reset(component.createWithInitialProperties(properties));
        item = qobject_cast<QQuickItem *>(root.get());
        if (item == nullptr || backdropItem == nullptr) {
            error = component.errorString();
            return false;
        }
        window = std::make_unique<QQuickWindow>();
        window->setGeometry(100, 80, vertical ? thickness : length, vertical ? length : thickness);
        backdropItem->setParentItem(window->contentItem());
        backdropItem->setSize(window->size());
        // The chip hands the strip the panel's cross extent less a 4 px inset
        // on each side.
        item->setParentItem(backdropItem);
        const int cross = thickness - 8;
        if (vertical) {
            item->setPosition(QPointF(4, 24));
            item->setWidth(cross);
            item->setHeight(item->implicitHeight());
        } else {
            item->setPosition(QPointF(24, 4));
            item->setHeight(cross);
            item->setWidth(item->implicitWidth());
        }
        window->show();
        if (!QTest::qWaitForWindowExposed(window.get()))
            return false;
        // The strip's implicit size settles after its tiles are polished; the
        // panel would have anchored the strip to its zone by then.
        QTest::qWait(50);
        if (vertical)
            item->setHeight(item->implicitHeight());
        else
            item->setWidth(item->implicitWidth());
        return true;
    }

    QList<QQuickItem *> tiles() const
    {
        QList<QQuickItem *> result;
        const auto visit = [&result](auto &&self, QQuickItem *current) -> void {
            if (current->objectName() == QLatin1StringView("quickLaunchEntry"))
                result.append(current);
            for (QQuickItem *child : current->childItems())
                self(self, child);
        };
        visit(visit, item);
        std::sort(result.begin(), result.end(), [](QQuickItem *left, QQuickItem *right) {
            return left->property("visualIndex").toInt() < right->property("visualIndex").toInt();
        });
        return result;
    }
    QQuickItem *icon(int position) const
    {
        return tiles().value(position)->findChild<QQuickItem *>(
            QStringLiteral("quickLaunchEntryIcon"));
    }
    QPoint centre(int position) const
    {
        QQuickItem *tile = tiles().value(position);
        return tile->mapToScene(QPointF(tile->width() / 2, tile->height() / 2)).toPoint();
    }
    // QTest drops a move to the position it last visited, and a new window can
    // reuse an old one's address, so every hover starts from a dead corner.
    void hover(int position)
    {
        QTest::mouseMove(window.get(), QPoint(window->width() - 1, window->height() - 1));
        QTest::mouseMove(window.get(), centre(position));
    }
    void leave()
    {
        QTest::mouseMove(window.get(), QPoint(window->width() - 1, window->height() - 1));
    }
    QObject *hoverState() const
    {
        return root->findChild<QObject *>(QStringLiteral("quickLaunchHover"));
    }
    // The shared name-tab window, or null while none is visible.
    static QQuickWindow *tabWindow()
    {
        for (QWindow *candidate : QGuiApplication::allWindows()) {
            auto *quick = qobject_cast<QQuickWindow *>(candidate);
            if (quick != nullptr && quick->objectName() == QLatin1String("quickLaunchNameTab")
                && quick->isVisible())
                return quick;
        }
        return nullptr;
    }
    static QQuickItem *tabPart(QQuickWindow *tab, const char *name)
    {
        return tab->findChild<QQuickItem *>(QString::fromLatin1(name));
    }
    // Where the tab body's centre sits along the panel, in screen pixels.
    qreal tabAlong(QQuickWindow *tab) const
    {
        QQuickItem *body = tabPart(tab, "quickLaunchNameTabBody");
        const QPointF centre = body->mapToScene(QPointF(body->width() / 2, body->height() / 2));
        return vertical ? tab->y() + centre.y() : tab->x() + centre.x();
    }
    qreal pinAlong(int position) const
    {
        const QPoint point = centre(position);
        return vertical ? window->y() + point.y() : window->x() + point.x();
    }
};

struct Fixture {
    LauncherStack stack;
    std::unique_ptr<Shell::Launcher::LauncherAppletController> launcher;
    std::unique_ptr<QuickLaunchController> quick;

    explicit Fixture(const QStringList &extraName = {})
    {
        QVERIFY(stack.addEntry(QStringLiteral("editor.desktop"), QStringLiteral("Fixture Editor"),
                               QStringLiteral("/bin/true")));
        QVERIFY(stack.addEntry(QStringLiteral("mail.desktop"), QStringLiteral("Fixture Mail"),
                               QStringLiteral("/bin/true")));
        QVERIFY(stack.addEntry(QStringLiteral("terminal.desktop"), QStringLiteral("Fixture Terminal"),
                               QStringLiteral("/bin/true")));
        QStringList pins{QStringLiteral("editor"), QStringLiteral("mail"),
                         QStringLiteral("terminal")};
        if (!extraName.isEmpty()) {
            QVERIFY(stack.addEntry(QStringLiteral("long.desktop"), extraName.constFirst(),
                                   QStringLiteral("/bin/true")));
            pins.append(QStringLiteral("long"));
        }
        QVERIFY(stack.scanner.start());
        stack.publishPinned(pins);
        launcher = std::make_unique<Shell::Launcher::LauncherAppletController>(
            &stack.scanner, &stack.persistence, &stack.executor, true);
        quick = std::make_unique<QuickLaunchController>(launcher.get(), true);
    }
};

} // namespace

class QuickLaunchHoverTests final : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void hoverGrowsOnlyThePointerPinAboveItsNeighbours();
    void nameTabOpensAwayFromTheScreenEdge_data();
    void nameTabOpensAwayFromTheScreenEdge();
    void tabFollowsToTheNextPinWithoutHiding();
    void tabHidesOnLeaveAndOnPress();
    void dockModeKeepsItsOwnZoomAndOpensNoTab();
    void reducedMotionIsInstant();
    void plateThemesGetWorkshopMarksAndRoundThemesDoNot();
    void textFollowsTheSizePreferenceAndLongNamesElide();
    void panelFactsComeFromTheHostingPanel();
    void writeReviewImages();

private:
    static bool nearly(qreal actual, qreal expected, qreal tolerance = 1.0)
    {
        return qAbs(actual - expected) <= tolerance;
    }
};

void QuickLaunchHoverTests::hoverGrowsOnlyThePointerPinAboveItsNeighbours()
{
    Fixture fixture;
    HoverHost host;
    Options options;
    options.plate = true;
    QVERIFY2(host.create(fixture.quick.get(), options), qPrintable(host.error));
    const auto tiles = host.tiles();
    QCOMPARE(tiles.size(), 3);
    QVector<QRectF> rest;
    for (QQuickItem *tile : tiles)
        rest.append(QRectF(tile->x(), tile->y(), tile->width(), tile->height()));
    QCOMPARE(host.icon(1)->property("scale").toDouble(), 1.0);

    host.hover(1);
    // 40 px strip, 20 px icons: min(1.6, (40 - 4) / 20) -> 1.6.
    QTRY_VERIFY(nearly(host.icon(1)->property("scale").toDouble(), 1.6, 0.01));
    QCOMPARE(host.icon(0)->property("scale").toDouble(), 1.0);
    QCOMPARE(host.icon(2)->property("scale").toDouble(), 1.0);
    QVERIFY(tiles.at(1)->z() > tiles.at(0)->z());
    QVERIFY(tiles.at(1)->z() > tiles.at(2)->z());
    // AGENT-GUARD of the dock zoom: layout and hit targets never move.
    for (int index = 0; index < tiles.size(); ++index) {
        QCOMPARE(QRectF(tiles.at(index)->x(), tiles.at(index)->y(), tiles.at(index)->width(),
                        tiles.at(index)->height()),
                 rest.at(index));
    }
    // The bloom stays inside the strip's cross extent less 4 px.
    QVERIFY(host.icon(1)->width() * host.icon(1)->property("scale").toDouble()
            <= host.item->width() - 4);

    host.leave();
    QTRY_COMPARE(host.icon(1)->property("scale").toDouble(), 1.0);
}

void QuickLaunchHoverTests::nameTabOpensAwayFromTheScreenEdge_data()
{
    QTest::addColumn<QString>("edge");
    QTest::addColumn<bool>("plate");
    for (const bool plate : {true, false}) {
        const QByteArray style = plate ? "plate-" : "round-";
        for (const char *edge : {"left", "right", "top", "bottom"})
            QTest::newRow(style + edge) << QString::fromLatin1(edge) << plate;
    }
}

void QuickLaunchHoverTests::nameTabOpensAwayFromTheScreenEdge()
{
    QFETCH(QString, edge);
    QFETCH(bool, plate);
    Fixture fixture;
    HoverHost host;
    Options options;
    options.edge = edge;
    options.plate = plate;
    options.theme = plate ? QStringLiteral("qind-qompany") : QStringLiteral("qinda-dark");
    QVERIFY2(host.create(fixture.quick.get(), options), qPrintable(host.error));
    QVERIFY(HoverHost::tabWindow() == nullptr);

    host.hover(1);
    QQuickWindow *tab = nullptr;
    QTRY_VERIFY((tab = HoverHost::tabWindow()) != nullptr);
    QQuickItem *body = HoverHost::tabPart(tab, "quickLaunchNameTabBody");
    QVERIFY(body != nullptr);
    QCOMPARE(body->property("label").toString(), QStringLiteral("Fixture Mail"));

    // The window is non-grabbing and input-transparent, and a child of the
    // panel window, so it never steals the hover or the clicks beneath it.
    QVERIFY(tab->flags().testFlag(Qt::WindowTransparentForInput));
    QVERIFY(tab->flags().testFlag(Qt::WindowDoesNotAcceptFocus));
    QCOMPARE(tab->flags() & Qt::WindowType_Mask, Qt::WindowFlags(Qt::ToolTip));
    QCOMPARE(tab->transientParent(), host.window.get());

    // Flush against the panel's inner edge, overlapping it by the 1 px
    // divider, extending away from the screen edge.
    const QRect panel = host.window->geometry();
    if (edge == QLatin1String("left")) {
        QCOMPARE(tab->x(), panel.right() + 1 - 1);
    } else if (edge == QLatin1String("right")) {
        QCOMPARE(tab->x() + tab->width(), panel.left() + 1);
    } else if (edge == QLatin1String("top")) {
        QCOMPARE(tab->y(), panel.bottom() + 1 - 1);
    } else {
        QCOMPARE(tab->y() + tab->height(), panel.top() + 1);
    }
    // Centred on the pin, and at least as thick as the tile along the panel.
    QTRY_VERIFY(nearly(host.tabAlong(tab), host.pinAlong(1)));
    const qreal slot = host.vertical ? body->height() : body->width();
    QVERIFY(slot >= host.tiles().at(1)->width());
    // The exclusive zone and input of the panel are untouched.
    QCOMPARE(host.window->geometry(), panel);
}

void QuickLaunchHoverTests::tabFollowsToTheNextPinWithoutHiding()
{
    Fixture fixture;
    HoverHost host;
    Options options;
    options.plate = true;
    QVERIFY2(host.create(fixture.quick.get(), options), qPrintable(host.error));
    host.hover(0);
    QQuickWindow *tab = nullptr;
    QTRY_VERIFY((tab = HoverHost::tabWindow()) != nullptr);
    QTRY_VERIFY(nearly(host.tabAlong(tab), host.pinAlong(0)));
    int hides = 0;
    connect(tab, &QWindow::visibleChanged, this, [&hides](bool visible) { hides += visible ? 0 : 1; });

    host.hover(1);
    QTRY_VERIFY(nearly(host.tabAlong(tab), host.pinAlong(1)));
    QCOMPARE(HoverHost::tabPart(tab, "quickLaunchNameTabBody")->property("label").toString(),
             QStringLiteral("Fixture Mail"));
    host.hover(2);
    QTRY_VERIFY(nearly(host.tabAlong(tab), host.pinAlong(2)));
    QTest::qWait(150); // past the leave grace
    QCOMPARE(hides, 0);
    QVERIFY(HoverHost::tabWindow() == tab);
    // Only the pin under the pointer is bloomed.
    QTRY_VERIFY(nearly(host.icon(2)->property("scale").toDouble(), 1.6, 0.01));
    QTRY_COMPARE(host.icon(1)->property("scale").toDouble(), 1.0);
}

void QuickLaunchHoverTests::tabHidesOnLeaveAndOnPress()
{
    Fixture fixture;
    HoverHost host;
    Options options;
    options.plate = true;
    QVERIFY2(host.create(fixture.quick.get(), options), qPrintable(host.error));
    host.hover(1);
    QTRY_VERIFY(HoverHost::tabWindow() != nullptr);
    host.leave();
    QTRY_VERIFY(HoverHost::tabWindow() == nullptr);

    host.hover(1);
    QTRY_VERIFY(HoverHost::tabWindow() != nullptr);
    QTest::mousePress(host.window.get(), Qt::LeftButton, {}, host.centre(1));
    QTRY_VERIFY(HoverHost::tabWindow() == nullptr);
    QTRY_COMPARE(host.icon(1)->property("scale").toDouble(), 1.0);
    QTest::mouseRelease(host.window.get(), Qt::LeftButton, {}, host.centre(1));
    // A click is not a drag; the pointer is still on the pin afterwards.
    QTRY_VERIFY(HoverHost::tabWindow() != nullptr);
}

void QuickLaunchHoverTests::dockModeKeepsItsOwnZoomAndOpensNoTab()
{
    Fixture fixture;
    HoverHost host;
    Options options;
    options.dockMode = true;
    options.edge = QStringLiteral("bottom");
    QVERIFY2(host.create(fixture.quick.get(), options), qPrintable(host.error));
    host.hover(1);
    QTest::qWait(250);
    QVERIFY(HoverHost::tabWindow() == nullptr);
    QVERIFY(!host.hoverState()->property("tabLoaded").toBool());
    QVERIFY(host.tiles().at(1)->findChild<QQuickItem *>(
                QStringLiteral("quickLaunchKeycap")) == nullptr);
    QCOMPARE(host.tiles().at(1)->property("bloom").toDouble(), 0.0);
    // The dock's own zoom never exceeds its 1.5 peak.
    QVERIFY(host.icon(1)->property("scale").toDouble() <= 1.5);
}

void QuickLaunchHoverTests::reducedMotionIsInstant()
{
    Fixture fixture;
    HoverHost host;
    Options options;
    options.plate = true;
    options.reducedMotion = true;
    QVERIFY2(host.create(fixture.quick.get(), options), qPrintable(host.error));
    host.hover(1);
    QQuickWindow *tab = nullptr;
    QTRY_VERIFY((tab = HoverHost::tabWindow()) != nullptr);
    QCOMPARE(tab->property("slideDuration").toInt(), 0);
    QCOMPARE(host.tiles().at(1)->property("growDuration").toInt(), 0);
    // Still grows, but without a transition.
    QTRY_VERIFY(nearly(host.icon(1)->property("scale").toDouble(), 1.6, 0.01));
    QCOMPARE(host.tiles().at(1)->property("bloom").toDouble(), 1.0);
}

void QuickLaunchHoverTests::plateThemesGetWorkshopMarksAndRoundThemesDoNot()
{
    Fixture fixture;
    {
        HoverHost host;
        Options options;
        options.plate = true;
        options.theme = QStringLiteral("qind-qompany");
        QVERIFY2(host.create(fixture.quick.get(), options), qPrintable(host.error));
        host.hover(1);
        QQuickWindow *tab = nullptr;
        QTRY_VERIFY((tab = HoverHost::tabWindow()) != nullptr);
        QVERIFY(HoverHost::tabPart(tab, "quickLaunchNameTabPlate")->isVisible());
        QVERIFY(HoverHost::tabPart(tab, "quickLaunchNameTabSeam")->isVisible());
        QVERIFY(HoverHost::tabPart(tab, "quickLaunchNameTabTape")->isVisible());
        QVERIFY(!HoverHost::tabPart(tab, "quickLaunchNameTabRound")->isVisible());
        // Capitals on tape.
        QCOMPARE(HoverHost::tabPart(tab, "quickLaunchNameTabText")->property("text").toString(),
                 QStringLiteral("FIXTURE MAIL"));
        // The keycap the grown icon sits on.
        QTRY_VERIFY(host.tiles().at(1)->findChild<QQuickItem *>(
                        QStringLiteral("quickLaunchKeycapFace")) != nullptr);
    }
    {
        HoverHost host;
        Options options;
        QVERIFY2(host.create(fixture.quick.get(), options), qPrintable(host.error));
        host.hover(1);
        QQuickWindow *tab = nullptr;
        QTRY_VERIFY((tab = HoverHost::tabWindow()) != nullptr);
        QVERIFY(HoverHost::tabPart(tab, "quickLaunchNameTabRound")->isVisible());
        QVERIFY(!HoverHost::tabPart(tab, "quickLaunchNameTabPlate")->isVisible());
        QVERIFY(!HoverHost::tabPart(tab, "quickLaunchNameTabSeam")->isVisible());
        QCOMPARE(HoverHost::tabPart(tab, "quickLaunchNameTabText")->property("text").toString(),
                 QStringLiteral("Fixture Mail"));
        QVERIFY(host.tiles().at(1)->findChild<QQuickItem *>(
                    QStringLiteral("quickLaunchKeycapFace")) == nullptr);
    }
}

void QuickLaunchHoverTests::textFollowsTheSizePreferenceAndLongNamesElide()
{
    const QString longName = QStringLiteral(
        "An Application With An Extraordinarily Long Name That Keeps Going And Going Well Past "
        "Any Sensible Width For A Tab Beside A Panel Bar");
    Fixture fixture({longName});
    int textPixels[2] = {0, 0};
    int iconSizes[2] = {0, 0};
    int index = 0;
    for (const double pointSize : {10.0, 15.0}) {
        HoverHost host;
        Options options;
        options.pointSize = pointSize;
        QVERIFY2(host.create(fixture.quick.get(), options), qPrintable(host.error));
        host.hover(1);
        QQuickWindow *tab = nullptr;
        QTRY_VERIFY((tab = HoverHost::tabWindow()) != nullptr);
        auto *text = HoverHost::tabPart(tab, "quickLaunchNameTabText");
        textPixels[index] = text->property("font").value<QFont>().pixelSize();
        // The icon cap scales with the text: min(20 * growth, cross - padding).
        iconSizes[index] = host.icon(1)->property("size").toInt();
        QCOMPARE(iconSizes[index], index == 0 ? 20 : 30);
        ++index;
    }
    QVERIFY(textPixels[1] > textPixels[0]);
    QCOMPARE(textPixels[0], qRound(10 * 96 / 72.0));
    QCOMPARE(textPixels[1], qRound(15 * 96 / 72.0));

    HoverHost host;
    QVERIFY2(host.create(fixture.quick.get(), Options{}), qPrintable(host.error));
    host.hover(3);
    QQuickWindow *tab = nullptr;
    QTRY_VERIFY((tab = HoverHost::tabWindow()) != nullptr);
    auto *text = HoverHost::tabPart(tab, "quickLaunchNameTabText");
    QVERIFY(text->property("text").toString().endsWith(QChar(0x2026)));
    QVERIFY(text->implicitWidth() <= 320.0);
}

void QuickLaunchHoverTests::panelFactsComeFromTheHostingPanel()
{
    Fixture fixture;
    HoverHost host;
    Options options;
    options.fakePanelHost = true;
    options.plate = true;
    options.edge = QStringLiteral("right");
    QVERIFY2(host.create(fixture.quick.get(), options), qPrintable(host.error));
    QObject *state = host.hoverState();
    QCOMPARE(state->property("edge").toString(), QStringLiteral("right"));
    QVERIFY(state->property("plateStyle").toBool());
}

void QuickLaunchHoverTests::writeReviewImages()
{
    const QString directory = qEnvironmentVariable("QINDAQT_REVIEW_DIR");
    if (directory.isEmpty())
        QSKIP("QINDAQT_REVIEW_DIR is not set");
    QDir().mkpath(directory);
    Fixture fixture;
    struct Review {
        const char *theme;
        bool plate;
        const char *edge;
        double pointSize;
    };
    const QList<Review> reviews{
        {"qind-qompany", true, "left", 10.0},         {"qind-qompany", true, "left", 15.0},
        {"qind-qompany-seawall", true, "left", 10.0}, {"qind-qompany-seawall", true, "left", 15.0},
        {"qinda-dark", false, "left", 10.0},          {"qinda-dark", false, "left", 15.0},
        {"qind-qompany", true, "right", 10.0},        {"qind-qompany", true, "top", 10.0},
        {"qind-qompany", true, "bottom", 10.0},       {"qinda-dark", false, "top", 10.0}};
    for (const Review &review : reviews) {
        HoverHost host;
        Options options;
        options.theme = QString::fromLatin1(review.theme);
        options.plate = review.plate;
        options.edge = QString::fromLatin1(review.edge);
        options.pointSize = review.pointSize;
        QVERIFY2(host.create(fixture.quick.get(), options), qPrintable(host.error));
        host.hover(1);
        QQuickWindow *tab = nullptr;
        QTRY_VERIFY((tab = HoverHost::tabWindow()) != nullptr);
        QTRY_VERIFY(nearly(host.tabAlong(tab), host.pinAlong(1)));
        QTRY_VERIFY(host.tiles().at(1)->property("bloom").toDouble() > 0.99);
        QTest::qWait(100);
        const QImage panelImage = host.window->grabWindow();
        const QImage tabImage = tab->grabWindow();
        // The desktop behind: a flat wallpaper-ish tone.
        const int pad = 16;
        const QRect bounds = host.window->geometry().united(tab->geometry());
        QImage sheet(bounds.width() + pad * 2, bounds.height() + pad * 2,
                     QImage::Format_ARGB32_Premultiplied);
        sheet.fill(QColor(QStringLiteral("#3a4650")));
        QPainter painter(&sheet);
        painter.drawImage(pad + host.window->x() - bounds.x(), pad + host.window->y() - bounds.y(),
                          panelImage);
        painter.drawImage(pad + tab->x() - bounds.x(), pad + tab->y() - bounds.y(), tabImage);
        painter.end();
        // Crop the long empty length of a panel to what carries the story.
        const QImage scaled = sheet.scaled(sheet.size() * 3, Qt::KeepAspectRatio,
                                           Qt::FastTransformation);
        const bool isLeft = QLatin1String(review.edge) == QLatin1String("left");
        QVERIFY(scaled.save(QStringLiteral("%1/quicklaunch-hover-%2%3-%4pt.png")
                                .arg(directory, QString::fromLatin1(review.theme),
                                     isLeft ? QString() : QStringLiteral("-") + QLatin1String(review.edge),
                                     QString::number(qRound(review.pointSize)))));
    }
}

QTEST_MAIN(QuickLaunchHoverTests)
#include "tst_quick_launch_hover.moc"
