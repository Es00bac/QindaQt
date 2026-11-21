// SPDX-License-Identifier: GPL-3.0-or-later
//
// The two maximized title-bar options (ADR-0463) in the chrome preference
// model: their own key scope, strict tokens, defaults that reproduce the
// shipped chrome, and the one flag a window's chrome map publishes.

#include "qindaqt/decoration_painter/decoration_painter.h"
#include "qindaqt/themes/theme_spec.h"

#include <QTest>

using namespace QindaQt::Decoration;

class MaximizedTitleOptionTests final : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void keysAreScopedApartFromTheArrangement();
    void defaultsKeepTheTitleBarShown();
    void tokensDecodeStrictlyAndRoundTrip();
    void onlyTheWindowOptionReachesTheWindowChromeMap();
};

void MaximizedTitleOptionTests::keysAreScopedApartFromTheArrangement()
{
    const auto keys = ChromePreferences::maximizedTitleKeys();
    QCOMPARE(keys, QStringList({QStringLiteral("appearance.windowMaximizedTitleBar"),
                                QStringLiteral("appearance.containerMaximizedTitleBar")}));
    // AGENT-GUARD: a running compositor already subscribes settingsKeys() and
    // decorationKeys(). Settings1 rejects a whole snapshot for one unknown
    // key, so a key added to either list would cost an older resident service
    // every title-bar arrangement instead of only this option.
    for (const auto &key : keys) {
        QVERIFY2(!ChromePreferences::settingsKeys().contains(key), qPrintable(key));
        QVERIFY2(!ChromePreferences::decorationKeys().contains(key), qPrintable(key));
        QCOMPARE(ChromePreferences::tokens(key),
                 QStringList({QStringLiteral("shown"), QStringLiteral("auto-hide")}));
    }
}

void MaximizedTitleOptionTests::defaultsKeepTheTitleBarShown()
{
    const ChromePreferences defaults;
    QVERIFY(!defaults.windowTitleAutoHides());
    QVERIFY(!defaults.containerTitleAutoHides());
    for (const auto &key : ChromePreferences::maximizedTitleKeys()) {
        QCOMPARE(defaults.token(key), QStringLiteral("shown"));
    }
    // Untouched chrome publishes a byte-identical map: the flag is absent.
    const QindaQt::Themes::ThemeSpec theme;
    const auto map = resolveWindowChrome(theme, defaults).toVariantMap();
    QVERIFY(!map.contains(QStringLiteral("maximizedTitleAutoHide")));
    QVERIFY(!DecorationChrome::fromVariantMap(map).maximizedTitleAutoHide);
}

void MaximizedTitleOptionTests::tokensDecodeStrictlyAndRoundTrip()
{
    ChromePreferences preferences;
    const QString windowKey(ChromePreferenceKeys::WindowMaximizedTitleBar);
    const QString containerKey(ChromePreferenceKeys::ContainerMaximizedTitleBar);
    QVERIFY(preferences.setToken(windowKey, QStringLiteral("auto-hide")));
    QVERIFY(!preferences.setToken(containerKey, QStringLiteral("hidden")));
    QVERIFY(!preferences.setToken(containerKey, QStringLiteral("theme")));
    QVERIFY(preferences.windowTitleAutoHides());
    QVERIFY(!preferences.containerTitleAutoHides());
    QVERIFY(preferences.setToken(containerKey, QStringLiteral("auto-hide")));

    const auto values = preferences.toSettingsValues();
    QCOMPARE(values.value(windowKey).toString(), QStringLiteral("auto-hide"));
    QCOMPARE(values.value(containerKey).toString(), QStringLiteral("auto-hide"));
    QCOMPARE(ChromePreferences::fromSettingsValues(values), preferences);

    // Tolerant decode: a mistyped or unknown value keeps the default, and a
    // snapshot that carries only these two keys leaves the rest at defaults.
    const auto partial = ChromePreferences::fromSettingsValues(
        {{windowKey, QStringLiteral("auto-hide")}, {containerKey, 7}});
    QVERIFY(partial.windowTitleAutoHides());
    QVERIFY(!partial.containerTitleAutoHides());
    ChromePreferences expected;
    expected.windowMaximizedTitleBar = QStringLiteral("auto-hide");
    QCOMPARE(partial, expected);
    QVERIFY(!ChromePreferences::fromSettingsValues(
                 {{windowKey, QStringLiteral("sometimes")}}).windowTitleAutoHides());
}

void MaximizedTitleOptionTests::onlyTheWindowOptionReachesTheWindowChromeMap()
{
    const QindaQt::Themes::ThemeSpec theme;
    ChromePreferences preferences;
    preferences.containerMaximizedTitleBar = QStringLiteral("auto-hide");
    QVERIFY(!resolveWindowChrome(theme, preferences).maximizedTitleAutoHide);

    preferences.windowMaximizedTitleBar = QStringLiteral("auto-hide");
    const auto chrome = resolveWindowChrome(theme, preferences);
    QVERIFY(chrome.maximizedTitleAutoHide);
    const auto map = chrome.toVariantMap();
    QCOMPARE(map.value(QStringLiteral("maximizedTitleAutoHide")).toBool(), true);
    QVERIFY(DecorationChrome::fromVariantMap(map).maximizedTitleAutoHide);
    // The option changes behaviour, never the bar's own look or height.
    preferences.windowMaximizedTitleBar = QStringLiteral("shown");
    auto shown = resolveWindowChrome(theme, preferences).toVariantMap();
    auto hidden = map;
    hidden.remove(QStringLiteral("maximizedTitleAutoHide"));
    QCOMPARE(hidden, shown);
    QCOMPARE(decorationTitleHeight(chrome),
             decorationTitleHeight(resolveWindowChrome(theme, preferences)));
}

QTEST_APPLESS_MAIN(MaximizedTitleOptionTests)
#include "tst_maximized_title_options.moc"
