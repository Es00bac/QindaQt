// SPDX-License-Identifier: GPL-3.0-or-later
// ADR-0465: the Urushi Atelier timepiece desktop card (placement in the work
// area, corner setting, solar arc, input pass-through, note-card yield, review
// renders).
#include "desktop_surface_qml_test_support.h"

#include <QDir>
#include <QImage>
#include <QLocale>
#include <QPainter>
#include <QQmlExtensionPlugin>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

Q_IMPORT_QML_PLUGIN(QindaQt_Shell_DesktopSurfacePlugin)
Q_IMPORT_QML_PLUGIN(QindaQt_Shell_IconsPlugin)

using namespace QindaQt::Tests::DesktopSurface;

namespace {

QVariantMap rectMap(const QRect &rect)
{
    return QVariantMap{{QStringLiteral("x"), rect.x()},
                       {QStringLiteral("y"), rect.y()},
                       {QStringLiteral("width"), rect.width()},
                       {QStringLiteral("height"), rect.height()}};
}

QVariantList outputs(const QMargins &reserved, const QSize &size = QSize(800, 600))
{
    const QRect geometry(QPoint(0, 0), size);
    QVariantMap entry = rectMap(geometry);
    entry.insert(QStringLiteral("name"), QStringLiteral("OFFSCREEN0"));
    entry.insert(QStringLiteral("workArea"), rectMap(geometry.marginsRemoved(reserved)));
    return {entry};
}

QVariantMap cardInstance(const QVariantMap &settings, const QString &status = QStringLiteral("ready"))
{
    return QVariantMap{
        {QStringLiteral("id"), QStringLiteral("atelier-card")},
        {QStringLiteral("plugin"), QStringLiteral("atelier-card")},
        {QStringLiteral("settings"), settings},
        {QStringLiteral("runtime"),
         QVariantMap{{QStringLiteral("status"), status},
                     {QStringLiteral("ready"), status == QLatin1String("ready")},
                     {QStringLiteral("entryPoint"), QStringLiteral("qindaqt.applets.atelier-card")},
                     {QStringLiteral("hostMode"), QStringLiteral("builtin")},
                     {QStringLiteral("grantedCapabilities"), QStringList()}}}};
}

QVariantList appletsWithCard(const QVariantMap &settings, const QString &status = QStringLiteral("ready"))
{
    QVariantList applets = makeApplets({});
    applets.append(cardInstance(settings, status));
    return applets;
}

const QDateTime kEvening(QDate(2026, 11, 22), QTime(21, 35));

} // namespace

class DesktopAtelierCardTests final : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void init();
    void cleanup();
    void existsOnlyWhenAReadyInstanceIsPresent();
    void displaysTimeDateAndSolarArc();
    void sitsInChosenCornerOfWorkArea();
    void yieldsToShortcutNote();
    void takesNoInput();
    void ignoresSecondaryOutput();
    void reviewPictures();

private:
    bool createHost(SurfaceHost *host, const QVariantMap &settings,
                    const QVariantList &outputRects = {},
                    const QString &screenName = QStringLiteral("OFFSCREEN0"),
                    const QString &primaryName = {});
    static QQuickItem *card(const SurfaceHost &host)
    {
        const auto found = host.visualItemsNamed(QStringLiteral("atelierCard"));
        return found.isEmpty() ? nullptr : found.first();
    }
    static QString textOf(QQuickItem *cardItem, const QString &name)
    {
        for (QQuickItem *item : cardItem->findChildren<QQuickItem *>(name))
            return item->property("text").toString();
        return {};
    }

    std::unique_ptr<QTemporaryDir> m_home;
    QByteArray m_previousHome;
    QByteArray m_previousDataHome;
    StubLauncher m_launcher;
};

void DesktopAtelierCardTests::initTestCase()
{
    QLocale::setDefault(QLocale::c());
}

void DesktopAtelierCardTests::init()
{
    m_home = std::make_unique<QTemporaryDir>();
    QVERIFY(m_home->isValid());
    m_previousHome = qgetenv("HOME");
    m_previousDataHome = qgetenv("XDG_DATA_HOME");
    qputenv("HOME", m_home->path().toLocal8Bit());
    qputenv("XDG_DATA_HOME", (m_home->path() + QStringLiteral("/.local/share")).toLocal8Bit());
    QVERIFY(QDir().mkpath(m_home->path() + QStringLiteral("/Desktop")));
}

void DesktopAtelierCardTests::cleanup()
{
    qputenv("HOME", m_previousHome);
    qputenv("XDG_DATA_HOME", m_previousDataHome);
    m_home.reset();
}

bool DesktopAtelierCardTests::createHost(SurfaceHost *host, const QVariantMap &settings,
                                         const QVariantList &outputRects, const QString &screenName,
                                         const QString &primaryName)
{
    QString error;
    if (!host->create(nullptr, &m_launcher, {}, &error, outputRects, screenName, primaryName)) {
        qWarning().noquote() << error;
        return false;
    }
    host->window->setProperty("applets", appletsWithCard(settings));
    if (!QTest::qWaitForWindowExposed(host->window.get()))
        return false;
    QQuickItem *cardItem = card(*host);
    if (cardItem != nullptr)
        cardItem->setProperty("fixedNow", kEvening);
    return true;
}

void DesktopAtelierCardTests::existsOnlyWhenAReadyInstanceIsPresent()
{
    SurfaceHost host;
    QString error;
    QVERIFY2(host.create(nullptr, &m_launcher, {}, &error), qPrintable(error));
    QVERIFY(QTest::qWaitForWindowExposed(host.window.get()));
    QVERIFY(card(host) == nullptr);

    host.window->setProperty("applets", appletsWithCard({}, QStringLiteral("placement-rejected")));
    QTest::qWait(50);
    QVERIFY(card(host) == nullptr);

    host.window->setProperty("applets", appletsWithCard({}));
    QTRY_VERIFY(card(host) != nullptr);
    QVERIFY(card(host)->isVisible());

    host.window->setProperty("applets", makeApplets({}));
    QTRY_VERIFY(card(host) == nullptr);
}

void DesktopAtelierCardTests::displaysTimeDateAndSolarArc()
{
    SurfaceHost host;
    QVERIFY(createHost(&host, {{QStringLiteral("format"), QStringLiteral("24-hour")}}));
    QQuickItem *c = nullptr;
    QTRY_VERIFY((c = card(host)) != nullptr);
    QTRY_COMPARE(textOf(c, QStringLiteral("atelierCardTime")), QStringLiteral("21:35"));
    QVERIFY(!textOf(c, QStringLiteral("atelierCardWeekday")).isEmpty());
    QVERIFY(!textOf(c, QStringLiteral("atelierCardDate")).isEmpty());
    const auto arcs = c->findChildren<QQuickItem *>(QStringLiteral("atelierCardSolarArc"));
    QVERIFY(!arcs.isEmpty());
    QVERIFY(arcs.first()->isVisible());

    host.window->setProperty("applets", appletsWithCard({{QStringLiteral("showSolarArc"), false}}));
    QTRY_VERIFY(!arcs.first()->isVisible());
}

void DesktopAtelierCardTests::sitsInChosenCornerOfWorkArea()
{
    const QMargins reserved(58, 36, 0, 68);
    const QRect work = QRect(0, 0, 800, 600).marginsRemoved(reserved);
    struct Case { const char *corner; bool left; bool top; };
    for (const Case testCase : {Case{"bottom-left", true, false},
                                Case{"top-left", true, true},
                                Case{"top-right", false, true},
                                Case{"bottom-right", false, false}}) {
        SurfaceHost host;
        QVERIFY(createHost(&host, {{QStringLiteral("corner"), QString::fromLatin1(testCase.corner)}},
                           outputs(reserved)));
        QQuickItem *c = nullptr;
        QTRY_VERIFY((c = card(host)) != nullptr);
        QTRY_VERIFY(c->width() > 0);
        const qreal expectedX = testCase.left ? work.left() + 24 : work.right() + 1 - 24 - c->width();
        const qreal expectedY = testCase.top ? work.top() + 24 : work.bottom() + 1 - 24 - c->height();
        const QPointF origin = c->mapToItem(host.window->contentItem(), QPointF(0, 0));
        QVERIFY2(qAbs(origin.x() - expectedX) < 1.0, testCase.corner);
        QVERIFY2(qAbs(origin.y() - expectedY) < 1.0, testCase.corner);
    }
}

void DesktopAtelierCardTests::yieldsToShortcutNote()
{
    SurfaceHost host;
    QVERIFY(createHost(&host, {{QStringLiteral("corner"), QStringLiteral("top-right")}},
                       outputs({0, 36, 0, 0})));
    QQuickItem *c = nullptr;
    QTRY_VERIFY((c = card(host)) != nullptr);
    QVERIFY(c->isVisible());
    host.window->setProperty("noteBounds", QRectF(800 - 16 - 320, 36 + 16, 320, 260));
    QTRY_VERIFY(!c->isVisible());
    host.window->setProperty("noteBounds", QRectF());
    QTRY_VERIFY(c->isVisible());
}

void DesktopAtelierCardTests::takesNoInput()
{
    SurfaceHost host;
    QVERIFY(createHost(&host, {}));
    QQuickItem *c = nullptr;
    QTRY_VERIFY((c = card(host)) != nullptr);
    QTRY_VERIFY(c->width() > 0);
    QVERIFY(c->acceptedMouseButtons() == Qt::NoButton);
    QVERIFY(!c->activeFocusOnTab());
    auto *menu = host.child<QObject>(QStringLiteral("desktopContextMenu"));
    QVERIFY(menu != nullptr);
    const QPointF centre = c->mapToItem(host.window->contentItem(),
                                        QPointF(c->width() / 2, c->height() / 2));
    host.clickWindow(Qt::RightButton, Qt::NoModifier, centre);
    QTRY_VERIFY(menu->property("opened").toBool());
    menu->setProperty("visible", false);
}

void DesktopAtelierCardTests::ignoresSecondaryOutput()
{
    QVariantList two;
    for (const auto &entry : {QPair<QString, QRect>{QStringLiteral("OFFSCREEN0"), QRect(0, 0, 800, 600)},
                              QPair<QString, QRect>{QStringLiteral("OFFSCREEN1"), QRect(800, 0, 800, 600)}}) {
        QVariantMap map = rectMap(entry.second);
        map.insert(QStringLiteral("name"), entry.first);
        two.append(map);
    }
    SurfaceHost host;
    QVERIFY(createHost(&host, {}, two, QStringLiteral("OFFSCREEN1"), QStringLiteral("OFFSCREEN0")));
    QQuickItem *c = nullptr;
    QTRY_VERIFY((c = card(host)) != nullptr);
    QVERIFY(!c->isVisible());
}

void DesktopAtelierCardTests::reviewPictures()
{
    const QString dir = qEnvironmentVariable("QINDAQT_REVIEW_DIR");
    if (dir.isEmpty())
        QSKIP("QINDAQT_REVIEW_DIR is not set");
    QDir().mkpath(dir);
    SurfaceHost host;
    QVERIFY(createHost(&host, {{QStringLiteral("format"), QStringLiteral("24-hour")}},
                       outputs({58, 36, 0, 68}, QSize(640, 360))));
    QQuickItem *c = nullptr;
    QTRY_VERIFY((c = card(host)) != nullptr);
    host.window->setGeometry(0, 0, 640, 360);
    QTest::qWait(250);
    QImage surface = host.window->grabWindow();
    QImage frame(surface.size(), QImage::Format_ARGB32_Premultiplied);
    {
        QPainter painter(&frame);
        QLinearGradient gradient(0, 0, frame.width(), frame.height());
        gradient.setColorAt(0.0, QColor("#0E0B10"));
        gradient.setColorAt(0.55, QColor("#211924"));
        gradient.setColorAt(1.0, QColor("#3A2B1D"));
        painter.fillRect(frame.rect(), gradient);
        painter.drawImage(0, 0, surface);
    }
    QVERIFY(frame.save(QStringLiteral("%1/atelier-card-preview.png").arg(dir)));
}

QTEST_MAIN(DesktopAtelierCardTests)
#include "tst_desktop_atelier_card.moc"
