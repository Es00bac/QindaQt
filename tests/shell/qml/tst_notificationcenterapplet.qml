// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtTest
import "../../../src/shell/qml" as ShellComponents

Item {
    id: testRoot
    width: 360
    height: 180

    property var theme: ({
        "cornerRadius": 8,
        "colors": {
            "surface": "#222624",
            "surfaceRaised": "#2c312e",
            "text": "#f2f1eb",
            "textMuted": "#a9afa9",
            "accent": "#8fc8b7",
            "accentText": "#10201b"
        }
    })

    QtObject {
        id: fakeAccess
        property bool centerOpen: false
        property bool doNotDisturbEnabled: false
        property bool privatePresentationAllowed: false
        property int toggleCalls: 0
        function toggle() { ++toggleCalls; }
    }

    QtObject {
        id: fakePowerAccess
        property string batteryLabel: "56%"
    }

    Component {
        id: appletComponent
        ShellComponents.NotificationCenterApplet {
            access: fakeAccess
            theme: testRoot.theme
        }
    }

    Component {
        id: dispatcherComponent
        ShellComponents.BuiltinAppletContent {
            width: 100
            height: 40
            applet: ({
                "plugin": "notification-center",
                "settings": {},
                "runtime": {
                    "ready": true,
                    "entryPoint": "qindaqt.applets.notification-center"
                }
            })
            theme: testRoot.theme
            liveApplets: true
            notificationCenterAppletAccess: fakeAccess
            powerAppletAccess: fakePowerAccess
        }
    }

    Component {
        id: clockChipComponent
        ShellComponents.AppletChip {
            applet: testRoot.runtimeApplet("qindaqt.applets.clock", true)
            theme: testRoot.theme
            liveApplets: true
            notificationCenterAppletAccess: fakeAccess
            powerAppletAccess: fakePowerAccess
        }
    }

    function runtimeApplet(entryPoint, ready) {
        const plugin = entryPoint === "qindaqt.applets.notification-center"
                       ? "notification-center"
                       : entryPoint === "qindaqt.applets.power"
                         ? "power" : "clock";
        return {
            "plugin": plugin,
            "settings": {},
            "runtime": {
                "ready": ready,
                "entryPoint": entryPoint
            }
        };
    }

    TestCase {
        name: "NotificationCenterApplet"
        when: windowShown

        function init() {
            fakeAccess.centerOpen = false;
            fakeAccess.doNotDisturbEnabled = false;
            fakeAccess.privatePresentationAllowed = true;
            fakeAccess.toggleCalls = 0;
        }

        function test_narrowActivationAndAccessibility() {
            const applet = createTemporaryObject(appletComponent, testRoot);
            verify(applet !== null);
            compare(applet.Accessible.role, Accessible.Button);
            compare(applet.Accessible.name, "Open notification center");
            applet.activate();
            compare(fakeAccess.toggleCalls, 1);

            fakeAccess.centerOpen = true;
            tryCompare(applet.Accessible, "name", "Close notification center");

            fakeAccess.doNotDisturbEnabled = true;
            tryCompare(applet.Accessible, "name",
                       "Close notification center; Do Not Disturb is on");
            const glyph = findChild(applet, "notificationCenterAppletGlyph");
            verify(glyph !== null);
            compare(glyph.text, "☾");
        }

        // Worn Luna dressing (ADR-0124): the real notifications glyph in
        // white; Do Not Disturb keeps its crescent, and unavailable dims.
        function test_lunaShowsTheWhiteNotificationsGlyph() {
            const applet = createTemporaryObject(appletComponent, testRoot,
                                                 { "luna": true });
            verify(applet !== null);
            const icon = findChild(applet, "notificationCenterAppletIcon");
            const glyph = findChild(applet, "notificationCenterAppletGlyph");
            verify(icon !== null && glyph !== null);
            verify(icon.visible);
            verify(!glyph.visible);
            compare(icon.name, "notifications");
            verify(icon.symbolic);
            verify(Qt.colorEqual(icon.color, "white"));
            compare(icon.opacity, 1.0);

            fakeAccess.doNotDisturbEnabled = true;
            tryVerify(() => glyph.visible);
            verify(!icon.visible);
            compare(glyph.text, "☾");
            verify(Qt.colorEqual(glyph.color, "white"));

            fakeAccess.doNotDisturbEnabled = false;
            fakeAccess.privatePresentationAllowed = false;
            tryVerify(() => icon.visible);
            compare(icon.opacity, 0.5);
        }

        function test_standardPathKeepsTheTextGlyph() {
            const applet = createTemporaryObject(appletComponent, testRoot);
            verify(applet !== null);
            verify(!findChild(applet, "notificationCenterAppletIcon").visible);
            const glyph = findChild(applet, "notificationCenterAppletGlyph");
            verify(glyph.visible);
            compare(glyph.text, "◉");
        }

        // Guards the missing `import QindaQt.Tokens` of desktop r56: a
        // ReferenceError in the Tokens-based size bindings leaves the implicit
        // size at 0 (and only logs), so assert the sizes are real.
        function test_implicitSizeComesFromTheTokenRamp() {
            const applet = createTemporaryObject(appletComponent, testRoot);
            verify(applet !== null);
            verify(applet.implicitWidth >= 36);
            verify(applet.implicitHeight >= 28);
            const tall = createTemporaryObject(appletComponent, testRoot,
                                               { "vertical": true });
            verify(tall.implicitWidth >= 40);
            verify(tall.implicitHeight >= 40);
        }

        function test_nullAccessIsDisabled() {
            const applet = createTemporaryObject(
                               appletComponent, testRoot, { "access": null });
            verify(applet !== null);
            verify(!applet.enabled);
            compare(applet.Accessible.name, "Notifications unavailable");
            applet.activate();
            compare(fakeAccess.toggleCalls, 0);
        }

        function test_privatePresentationDeniedIsUnavailable() {
            fakeAccess.privatePresentationAllowed = false;
            const applet = createTemporaryObject(appletComponent, testRoot);
            verify(applet !== null);
            verify(!applet.enabled);
            compare(applet.Accessible.name, "Notifications unavailable");
            const glyph = findChild(applet, "notificationCenterAppletGlyph");
            verify(glyph !== null);
            compare(glyph.text, "○");
            applet.activate();
            compare(fakeAccess.toggleCalls, 0);
        }

        function test_dispatcherMapsRegisteredEntryPoint() {
            const dispatcher = createTemporaryObject(dispatcherComponent, testRoot);
            verify(dispatcher !== null);
            verify(dispatcher.hasLiveContent);
            verify(dispatcher.notificationCenterReady);
            verify(!dispatcher.clockReady);
            const applet = findChild(dispatcher, "notificationCenterApplet");
            verify(applet !== null);
            verify(applet.visible);
            applet.activate();
            compare(fakeAccess.toggleCalls, 1);
        }


        function test_dispatcherMapsEveryCompiledRenderer() {
            const clockDispatcher = createTemporaryObject(
                                      dispatcherComponent, testRoot,
                                      { "applet": testRoot.runtimeApplet(
                                          "qindaqt.applets.clock", true) });
            verify(clockDispatcher !== null);
            verify(clockDispatcher.hasLiveContent);
            verify(clockDispatcher.clockReady);
            verify(!clockDispatcher.notificationCenterReady);
            const clock = findChild(clockDispatcher, "clockApplet");
            const notifications = findChild(clockDispatcher,
                                            "notificationCenterApplet");
            verify(clock !== null);
            verify(clock.visible);
            compare(notifications, null);

            const powerDispatcher = createTemporaryObject(
                                      dispatcherComponent, testRoot,
                                      { "applet": testRoot.runtimeApplet(
                                          "qindaqt.applets.power", true) });
            verify(powerDispatcher !== null);
            verify(powerDispatcher.hasLiveContent);
            verify(powerDispatcher.powerReady);
            verify(!powerDispatcher.clockReady);
            verify(!powerDispatcher.notificationCenterReady);
            const power = findChild(powerDispatcher, "powerApplet");
            verify(power !== null);
            verify(power.visible);
        }

        function test_dispatcherFailsClosedForUnregisteredOrUnavailableContent() {
            const unknown = createTemporaryObject(
                                dispatcherComponent, testRoot,
                                { "applet": testRoot.runtimeApplet(
                                    "qindaqt.applets.not-registered", true) });
            verify(unknown !== null);
            verify(!unknown.hasLiveContent);
            verify(!unknown.clockReady);
            verify(!unknown.notificationCenterReady);
            verify(!unknown.powerReady);

            const unready = createTemporaryObject(
                                dispatcherComponent, testRoot,
                                { "applet": testRoot.runtimeApplet(
                                    "qindaqt.applets.notification-center",
                                    false) });
            verify(unready !== null);
            verify(!unready.hasLiveContent);

            const preview = createTemporaryObject(
                                dispatcherComponent, testRoot,
                                { "liveApplets": false });
            verify(preview !== null);
            verify(!preview.hasLiveContent);
        }

        function test_clockChipHasNoNotificationActivationSurface() {
            const chip = createTemporaryObject(clockChipComponent, testRoot);
            verify(chip !== null);
            verify(findChild(chip, "clockApplet") !== null);
            compare(findChild(chip, "notificationCenterToggle"), null);
            compare(fakeAccess.toggleCalls, 0);
        }
    }
}
