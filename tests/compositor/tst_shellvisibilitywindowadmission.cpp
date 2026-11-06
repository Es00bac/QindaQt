// SPDX-License-Identifier: GPL-3.0-or-later
#include "shellvisibilitywindowadmission.h"

#include <QtTest>

#include <limits>

using namespace QindaQt::Compositor::KWinIntegration;

class ShellVisibilityWindowAdmissionTest final : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void includesOrdinaryDialogsAndTransients();
    void excludesShellAndSpecialSurfaces();
    void excludesDeadInternalAndUnmanagedWindows();
    void excludesFullyTransparentWindowsButKeepsTrackingThem();
    void keepsTranslucentAndUnreadableOpacityWindowsAdmitted();
};

void ShellVisibilityWindowAdmissionTest::includesOrdinaryDialogsAndTransients()
{
    ShellVisibilityWindowAdmission window{.exists = true,
                                           .managed = true,
                                           .normal = true};
    QVERIFY(admitsShellVisibilityWindow(window));
    QVERIFY(tracksShellVisibilityWindow(window));

    window.normal = false;
    window.dialog = true;
    window.transient = true;
    QVERIFY(admitsShellVisibilityWindow(window));

    window.dialog = false;
    window.utility = true;
    QVERIFY(admitsShellVisibilityWindow(window));
}

void ShellVisibilityWindowAdmissionTest::excludesShellAndSpecialSurfaces()
{
    ShellVisibilityWindowAdmission window{.exists = true,
                                           .managed = true,
                                           .normal = true};
    for (auto excluded : {&ShellVisibilityWindowAdmission::desktop,
                          &ShellVisibilityWindowAdmission::dock,
                          &ShellVisibilityWindowAdmission::splash,
                          &ShellVisibilityWindowAdmission::tooltip,
                          &ShellVisibilityWindowAdmission::menu,
                          &ShellVisibilityWindowAdmission::popup}) {
        window.*excluded = true;
        QVERIFY(!admitsShellVisibilityWindow(window));
        // Splitting tracking from admission must not widen what is watched.
        QVERIFY(!tracksShellVisibilityWindow(window));
        window.*excluded = false;
    }
}

void ShellVisibilityWindowAdmissionTest::excludesDeadInternalAndUnmanagedWindows()
{
    ShellVisibilityWindowAdmission window{.exists = true,
                                           .managed = true,
                                           .normal = true};
    window.deleted = true;
    QVERIFY(!admitsShellVisibilityWindow(window));
    QVERIFY(!tracksShellVisibilityWindow(window));
    window.deleted = false;
    window.internal = true;
    QVERIFY(!admitsShellVisibilityWindow(window));
    window.internal = false;
    window.managed = false;
    QVERIFY(!admitsShellVisibilityWindow(window));
    window.managed = true;
    window.exists = false;
    QVERIFY(!admitsShellVisibilityWindow(window));
    QVERIFY(!tracksShellVisibilityWindow(window));
}

void ShellVisibilityWindowAdmissionTest::
    excludesFullyTransparentWindowsButKeepsTrackingThem()
{
    // The window xwaylandvideobridge 0.5 maps at login, as KWin projects it:
    // an ordinary managed NORMAL window whose _NET_WM_WINDOW_OPACITY is 0.
    // KWin activates it, and admitted it was the active fullscreen window
    // covering the output, which hid the dock and vetoed every reveal.
    ShellVisibilityWindowAdmission bridge{.exists = true,
                                           .managed = true,
                                           .normal = true,
                                           .opacity = 0.0};
    QVERIFY(!admitsShellVisibilityWindow(bridge));
    // Still watched, so becoming visible republishes the snapshot.
    QVERIFY(tracksShellVisibilityWindow(bridge));

    bridge.normal = false;
    bridge.dialog = true;
    QVERIFY(!admitsShellVisibilityWindow(bridge));
    QVERIFY(tracksShellVisibilityWindow(bridge));

    // Transparency never admits a kind that is excluded anyway.
    bridge.dialog = false;
    bridge.dock = true;
    QVERIFY(!tracksShellVisibilityWindow(bridge));
}

void ShellVisibilityWindowAdmissionTest::
    keepsTranslucentAndUnreadableOpacityWindowsAdmitted()
{
    ShellVisibilityWindowAdmission window{.exists = true,
                                           .managed = true,
                                           .normal = true};
    // 0.1 is the floor of KWin's own decrease-opacity action: a window the
    // user dimmed stays visible and keeps taking part in panel policy.
    for (const double opacity : {0.1, 0.5, 1.0}) {
        window.opacity = opacity;
        QVERIFY2(admitsShellVisibilityWindow(window),
                 qPrintable(QString::number(opacity)));
    }
    window.opacity = std::numeric_limits<double>::quiet_NaN();
    QVERIFY(admitsShellVisibilityWindow(window));
}

QTEST_APPLESS_MAIN(ShellVisibilityWindowAdmissionTest)

#include "tst_shellvisibilitywindowadmission.moc"
