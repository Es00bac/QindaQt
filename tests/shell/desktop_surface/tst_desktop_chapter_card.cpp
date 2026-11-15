// SPDX-License-Identifier: GPL-3.0-or-later

// ADR-0455: the chapter card, a desktop-zone applet drawn by the desktop
// surface. The rows host the real compiled surface offscreen, give it the
// same resolved-inventory and `outputRects` shapes DesktopSurfaceController
// publishes, and inject "now". Review pictures are written only when
// QINDAQT_REVIEW_DIR is set (run once per QT_SCALE_FACTOR for 1x and 2x).

#include "desktop_surface_qml_test_support.h"

#include <QDir>
#include <QFile>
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
        {QStringLiteral("id"), QStringLiteral("chapter-card")},
        {QStringLiteral("plugin"), QStringLiteral("chapter-card")},
        {QStringLiteral("settings"), settings},
        {QStringLiteral("runtime"),
         QVariantMap{{QStringLiteral("status"), status},
                     {QStringLiteral("ready"), status == QLatin1String("ready")},
                     {QStringLiteral("entryPoint"), QStringLiteral("qindaqt.applets.chapter-card")},
                     {QStringLiteral("hostMode"), QStringLiteral("builtin")},
                     {QStringLiteral("grantedCapabilities"), QStringList()}}}};
}

// The surface's icon inventory plus a chapter card instance.
QVariantList appletsWithCard(const QVariantMap &settings, const QString &status = QStringLiteral("ready"))
{
    QVariantList applets = makeApplets({});
    applets.append(cardInstance(settings, status));
    return applets;
}

const QDateTime kSunday(QDate(2026, 11, 15), QTime(11, 40));

} // namespace

class DesktopChapterCardTests final : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void init();
    void cleanup();
    void existsOnlyWhenAReadyInstanceIsPresent();
    void showsTheDayWeekdayDateAndTime();
    void formatSettingChangesTheTime();
    void dayCountCanBeHidden();
    void sitsInTheChosenCornerOfTheWorkArea();
    void yieldsToTheShortcutNote();
    void takesNoInput();
    void ignoresASecondaryOutput();
    void reviewPictures();

private:
    bool createHost(SurfaceHost *host, const QVariantMap &settings,
                    const QVariantList &outputRects = {},
                    const QString &screenName = QStringLiteral("OFFSCREEN0"),
                    const QString &primaryName = {});
    static QQuickItem *card(const SurfaceHost &host)
    {
        const auto found = host.visualItemsNamed(QStringLiteral("chapterCard"));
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

void DesktopChapterCardTests::initTestCase()
{
    // The card reads Qt.locale(); pin it so weekday, month and the short time
    // format are the same wherever the suite runs.
    QLocale::setDefault(QLocale::c());
}

void DesktopChapterCardTests::init()
{
    m_home = std::make_unique<QTemporaryDir>();
    QVERIFY(m_home->isValid());
    m_previousHome = qgetenv("HOME");
    m_previousDataHome = qgetenv("XDG_DATA_HOME");
    qputenv("HOME", m_home->path().toLocal8Bit());
    qputenv("XDG_DATA_HOME", (m_home->path() + QStringLiteral("/.local/share")).toLocal8Bit());
    QVERIFY(QDir().mkpath(m_home->path() + QStringLiteral("/Desktop")));
}

void DesktopChapterCardTests::cleanup()
{
    qputenv("HOME", m_previousHome);
    qputenv("XDG_DATA_HOME", m_previousDataHome);
    m_home.reset();
}

bool DesktopChapterCardTests::createHost(SurfaceHost *host, const QVariantMap &settings,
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
        cardItem->setProperty("fixedNow", kSunday);
    return true;
}

void DesktopChapterCardTests::existsOnlyWhenAReadyInstanceIsPresent()
{
    SurfaceHost host;
    QString error;
    QVERIFY2(host.create(nullptr, &m_launcher, {}, &error), qPrintable(error));
    QVERIFY(QTest::qWaitForWindowExposed(host.window.get()));
    // The profile has no chapter card: only the icon applet is resolved.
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

void DesktopChapterCardTests::showsTheDayWeekdayDateAndTime()
{
    SurfaceHost host;
    QVERIFY(createHost(&host, {{QStringLiteral("format"), QStringLiteral("24-hour")}}));
    QQuickItem *c = nullptr;
    QTRY_VERIFY((c = card(host)) != nullptr);
    QTRY_COMPARE(textOf(c, QStringLiteral("chapterCardDay")), QStringLiteral("DAY 319"));
    QCOMPARE(textOf(c, QStringLiteral("chapterCardWeekday")), QStringLiteral("SUNDAY"));
    QCOMPARE(textOf(c, QStringLiteral("chapterCardDate")), QStringLiteral("15 November"));
    QCOMPARE(textOf(c, QStringLiteral("chapterCardTime")), QStringLiteral("11:40"));
    // One static-text node reads the whole card.
    QAccessibleInterface *iface = QAccessible::queryAccessibleInterface(c);
    QVERIFY(iface != nullptr);
    QCOMPARE(iface->text(QAccessible::Name), QStringLiteral("Sunday 15 November, 11:40, day 319"));
    QCOMPARE(iface->role(), QAccessible::StaticText);
    // Minimum width 260; the plate is the ground.
    QVERIFY(c->width() >= 260);
}

void DesktopChapterCardTests::formatSettingChangesTheTime()
{
    SurfaceHost host;
    QVERIFY(createHost(&host, {{QStringLiteral("format"), QStringLiteral("12-hour")}}));
    QQuickItem *c = nullptr;
    QTRY_VERIFY((c = card(host)) != nullptr);
    QTRY_COMPARE(textOf(c, QStringLiteral("chapterCardTime")), QStringLiteral("11:40 AM"));
    host.window->setProperty("applets",
                             appletsWithCard({{QStringLiteral("format"), QStringLiteral("locale")}}));
    QTRY_VERIFY((c = card(host)) != nullptr);
    c->setProperty("fixedNow", kSunday);
    // The C locale's short time format is HH:mm.
    QTRY_COMPARE(textOf(c, QStringLiteral("chapterCardTime")), QStringLiteral("11:40"));
}

void DesktopChapterCardTests::dayCountCanBeHidden()
{
    SurfaceHost host;
    QVERIFY(createHost(&host, {{QStringLiteral("showDayCount"), false}}));
    QQuickItem *c = nullptr;
    QTRY_VERIFY((c = card(host)) != nullptr);
    const auto tapes = c->findChildren<QQuickItem *>(QStringLiteral("chapterCardTape"));
    QVERIFY(!tapes.isEmpty());
    QVERIFY(!tapes.first()->isVisible());
    QAccessibleInterface *iface = QAccessible::queryAccessibleInterface(c);
    QCOMPARE(iface->text(QAccessible::Name), QStringLiteral("Sunday 15 November, 11:40"));
}

void DesktopChapterCardTests::sitsInTheChosenCornerOfTheWorkArea()
{
    // A 28 px top bar and a 48 px left roster reserve part of the output.
    const QMargins reserved(48, 28, 0, 0);
    const QRect work = QRect(0, 0, 800, 600).marginsRemoved(reserved);
    struct Case {
        const char *corner;
        bool left;
        bool top;
    };
    for (const Case &testCase : {Case{"bottom-left", true, false}, Case{"bottom-right", false, false},
                                 Case{"top-left", true, true}, Case{"top-right", false, true}}) {
        SurfaceHost host;
        QVERIFY(createHost(&host, {{QStringLiteral("corner"), QString::fromLatin1(testCase.corner)}},
                           outputs(reserved)));
        QQuickItem *c = nullptr;
        QTRY_VERIFY((c = card(host)) != nullptr);
        QTRY_VERIFY(c->width() > 0);
        const qreal expectedX = testCase.left ? work.left() + 24 : work.right() + 1 - 24 - c->width();
        const qreal expectedY = testCase.top ? work.top() + 24 : work.bottom() + 1 - 24 - c->height();
        const QPointF origin = c->mapToItem(host.window->contentItem(), QPointF(0, 0));
        QVERIFY2(qAbs(origin.x() - expectedX) < 0.5, testCase.corner);
        QVERIFY2(qAbs(origin.y() - expectedY) < 0.5, testCase.corner);
    }
}

void DesktopChapterCardTests::yieldsToTheShortcutNote()
{
    SurfaceHost host;
    QVERIFY(createHost(&host, {{QStringLiteral("corner"), QStringLiteral("top-right")}},
                       outputs({0, 28, 0, 0})));
    QQuickItem *c = nullptr;
    QTRY_VERIFY((c = card(host)) != nullptr);
    QVERIFY(c->isVisible());
    // The note card sits 16 px inside the top-right of the work area, 320 wide.
    host.window->setProperty("noteBounds", QRectF(800 - 16 - 320, 28 + 16, 320, 260));
    QTRY_VERIFY(!c->isVisible());
    host.window->setProperty("noteBounds", QRectF());
    QTRY_VERIFY(c->isVisible());
    // A note elsewhere does not matter.
    host.window->setProperty("noteBounds", QRectF(0, 500, 100, 50));
    QVERIFY(c->isVisible());
}

void DesktopChapterCardTests::takesNoInput()
{
    SurfaceHost host;
    QVERIFY(createHost(&host, {}));
    QQuickItem *c = nullptr;
    QTRY_VERIFY((c = card(host)) != nullptr);
    QTRY_VERIFY(c->width() > 0);
    // Nothing in the card's tree accepts pointer buttons or takes focus.
    QVERIFY(c->acceptedMouseButtons() == Qt::NoButton);
    QVERIFY(!c->activeFocusOnTab());
    QVERIFY(c->flags().testFlag(QQuickItem::ItemAcceptsInputMethod) == false);
    // A right click at its centre reaches the desktop surface's own handler.
    auto *menu = host.child<QObject>(QStringLiteral("desktopContextMenu"));
    QVERIFY(menu != nullptr);
    const QPointF centre = c->mapToItem(host.window->contentItem(),
                                        QPointF(c->width() / 2, c->height() / 2));
    host.clickWindow(Qt::RightButton, Qt::NoModifier, centre);
    QTRY_VERIFY(menu->property("opened").toBool());
    menu->setProperty("visible", false);
}

void DesktopChapterCardTests::ignoresASecondaryOutput()
{
    QVariantList two;
    for (const auto &entry : {QPair<QString, QRect>{QStringLiteral("OFFSCREEN0"), QRect(0, 0, 800, 600)},
                              QPair<QString, QRect>{QStringLiteral("OFFSCREEN1"), QRect(800, 0, 800, 600)}}) {
        QVariantMap map = rectMap(entry.second);
        map.insert(QStringLiteral("name"), entry.first);
        two.append(map);
    }
    SurfaceHost host;
    // This surface drives OFFSCREEN1; the primary output is OFFSCREEN0.
    QVERIFY(createHost(&host, {}, two, QStringLiteral("OFFSCREEN1"), QStringLiteral("OFFSCREEN0")));
    QQuickItem *c = nullptr;
    QTRY_VERIFY((c = card(host)) != nullptr);
    QVERIFY(!c->isVisible());
}

void DesktopChapterCardTests::reviewPictures()
{
    const QString dir = qEnvironmentVariable("QINDAQT_REVIEW_DIR");
    if (dir.isEmpty())
        QSKIP("QINDAQT_REVIEW_DIR is not set");
    QDir().mkpath(dir);
    // The surface is transparent over the wallpaper; the picture puts a
    // two-colour gradient ground under it so the 94% plate shows.
    SurfaceHost host;
    QVERIFY(createHost(&host, {{QStringLiteral("format"), QStringLiteral("24-hour")}},
                       outputs({0, 28, 0, 0}, QSize(640, 360))));
    QQuickItem *c = nullptr;
    QTRY_VERIFY((c = card(host)) != nullptr);
    host.window->setGeometry(0, 0, 640, 360);
    QTest::qWait(300);
    QImage surface = host.window->grabWindow();
    const int scale = qRound(host.window->effectiveDevicePixelRatio());
    QImage frame(surface.size(), QImage::Format_ARGB32_Premultiplied);
    {
        QPainter painter(&frame);
        QLinearGradient gradient(0, 0, frame.width(), frame.height());
        gradient.setColorAt(0.0, QColor(0x2f, 0x6f, 0x8f));
        gradient.setColorAt(0.55, QColor(0x8a, 0x9b, 0x6a));
        gradient.setColorAt(1.0, QColor(0xd9, 0x9a, 0x4e));
        painter.fillRect(frame.rect(), gradient);
        painter.setPen(QPen(QColor(255, 255, 255, 70), 2 * scale));
        for (int x = -frame.height(); x < frame.width(); x += 60 * scale)
            painter.drawLine(x, frame.height(), x + frame.height(), 0);
        painter.drawImage(0, 0, surface);
    }
    const QString themeTag = qEnvironmentVariable("QINDAQT_REVIEW_THEME", QStringLiteral("dark"));
    QVERIFY(frame.save(QStringLiteral("%1/chapter-card-%2-%3x.png").arg(dir, themeTag).arg(scale)));
}

QTEST_MAIN(DesktopChapterCardTests)
#include "tst_desktop_chapter_card.moc"
