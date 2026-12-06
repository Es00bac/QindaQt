// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as Controls
import QindaTK as Tk

// AGENT-NOTE: ADR-0467 -- an ordinary, decorated, movable toplevel (app ID
// qindaqt-keyring-prompt), not a layer-shell overlay. The content order is the
// contract: headline (what), "Why this is appearing" (the declared reason, the
// observed agent, or an explicit "no reason"), "Who is asking", "What approval
// allows", then Details. ADR-0432 still holds: Deny is focused first, password
// fields stay hidden until Continue, Escape and closing the window deny, all
// dynamic text is PlainText already escaped by PromptController, and Deny stays
// reachable while the content scrolls.
Window {
    id: root
    objectName: "keyringPromptWindow"
    visible: false
    color: Tk.Theme.color.panel
    title: qsTr("Keyring request — %1").arg(prompt.headline)

    readonly property real pad: Tk.Theme.space.lg
    readonly property bool hasReason: prompt.reason.length > 0
    readonly property bool hasAgent: prompt.agent.length > 0
    // The explanation is the requester's own words only when a reason exists;
    // the colour shifts to caution whenever the dialog cannot show one.
    readonly property color whyColor: hasReason ? Tk.Theme.color.info : Tk.Theme.color.warning
    readonly property string attributionText: {
        const source = prompt.reasonSource.length > 0 ? prompt.reasonSource : qsTr("the requesting program")
        return hasAgent
            ? qsTr("— written by %1, running under %2. The system has not verified this explanation.").arg(source).arg(prompt.agent)
            : qsTr("— written by %1. The system has not verified this explanation.").arg(source)
    }
    readonly property string operationText: hasReason || hasAgent
        ? prompt.operation : prompt.operation + " " + qsTr("No reason was given.")
    property bool detailsOpen: false

    // About 560 px wide; the height fits the content up to 80% of the screen, and
    // anything longer scrolls inside the window while the buttons stay in view.
    width: 560
    minimumWidth: 440
    minimumHeight: 320
    height: Math.min(Math.ceil(layout.implicitHeight + pad * 2),
                     Math.round(Screen.desktopAvailableHeight * 0.8))

    onClosing: prompt.cancel()
    function focusInitialField() {
        if (!prompt.reviewed || prompt.confirming) denyButton.forceActiveFocus()
        else if (prompt.changing) oldPassword.forceActiveFocus()
        else password.forceActiveFocus()
    }
    onActiveChanged: { if (active) focusInitialField() }

    component RequestText: Tk.Label {
        Layout.fillWidth: true
        textFormat: Text.PlainText
        wrapMode: Text.Wrap
        elide: Text.ElideNone
    }
    component SectionTitle: RequestText {
        font.bold: true
        font.pixelSize: Tk.Theme.font.small
        muted: true
        Accessible.role: Accessible.Heading
    }
    // AGENT-NOTE: inline components cannot see ids of the enclosing file, so the
    // scroll view is passed in; it keeps a focused field inside the viewport.
    component PasswordField: Tk.TextField {
        property Controls.ScrollView scrollView
        Layout.fillWidth: true
        enabled: visible
        echoMode: TextInput.Password
        maximumLength: 4096
        onActiveFocusChanged: {
            if (activeFocus && scrollView)
                scrollView.contentItem.contentY = Math.max(0, y + height - scrollView.availableHeight)
        }
    }

    Item {
        anchors.fill: parent
        focus: true
        Keys.onEscapePressed: prompt.cancel()
        Accessible.role: Accessible.Dialog
        Accessible.name: prompt.headline
        Accessible.description: (root.hasReason ? prompt.reason + " " + root.attributionText : root.operationText)
            + " " + prompt.requester + ". " + prompt.scope

        ColumnLayout {
            id: layout
            anchors.fill: parent
            anchors.margins: root.pad
            spacing: Tk.Theme.space.md

            Controls.ScrollView {
                id: scroll
                objectName: "keyringRequestScroll"
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredHeight: content.implicitHeight
                Layout.minimumHeight: 120
                clip: true
                contentWidth: availableWidth

                ColumnLayout {
                    id: content
                    width: scroll.availableWidth
                    spacing: Tk.Theme.space.md

                    Tk.Heading {
                        objectName: "keyringHeadline"
                        Layout.fillWidth: true
                        level: 2
                        text: prompt.headline
                        wrapMode: Text.Wrap
                        elide: Text.ElideNone
                        Accessible.role: Accessible.Heading
                    }

                    // Why this is appearing: always present, always the first thing read.
                    Rectangle {
                        id: whyBlock
                        objectName: "keyringWhyBlock"
                        Layout.fillWidth: true
                        implicitHeight: why.implicitHeight + Tk.Theme.space.md * 2
                        radius: Tk.Theme.radius.sm
                        color: Tk.Theme.alpha(root.whyColor, 0.15)
                        Rectangle {
                            width: 3
                            radius: width / 2
                            color: root.whyColor
                            anchors { left: parent.left; top: parent.top; bottom: parent.bottom }
                        }
                        ColumnLayout {
                            id: why
                            anchors {
                                left: parent.left; right: parent.right; top: parent.top
                                margins: Tk.Theme.space.md; leftMargin: Tk.Theme.space.md + 3
                            }
                            spacing: Tk.Theme.space.sm
                            SectionTitle { text: qsTr("Why this is appearing") }
                            RequestText {
                                objectName: "keyringWhyReason"
                                visible: root.hasReason
                                text: qsTr("“%1”").arg(prompt.reason)
                                font.pixelSize: Tk.Theme.font.large
                                font.weight: Font.DemiBold
                            }
                            RequestText {
                                objectName: "keyringWhyAttribution"
                                visible: root.hasReason
                                text: root.attributionText
                            }
                            RequestText {
                                objectName: "keyringWhyAgentOnly"
                                visible: !root.hasReason && root.hasAgent
                                text: qsTr("%1 asked for your keyring but did not say why. Deny unless you expected this.").arg(prompt.agent)
                                font.pixelSize: Tk.Theme.font.large
                                font.weight: Font.DemiBold
                            }
                            RequestText {
                                objectName: "keyringOperation"
                                text: root.operationText
                                muted: root.hasReason || root.hasAgent
                                font.weight: root.hasReason || root.hasAgent ? Font.Normal : Font.DemiBold
                            }
                            RequestText {
                                objectName: "keyringWhyAdoption"
                                visible: prompt.offersSignInPassword
                                text: qsTr("After you unlock, your keyring password becomes your sign-in password, so signing in unlocks it automatically.")
                            }
                        }
                    }

                    SectionTitle { Layout.topMargin: Tk.Theme.space.sm; text: qsTr("Who is asking") }
                    RequestText {
                        objectName: "keyringRequester"
                        text: prompt.requester
                        font.bold: true
                    }
                    RequestText { objectName: "keyringRequesterDetails"; text: prompt.requesterDetails }
                    RequestText {
                        objectName: "keyringAgent"
                        visible: root.hasAgent
                        text: prompt.agentContext
                    }
                    RequestText {
                        objectName: "keyringIdentityWarning"
                        visible: prompt.requesterKnown && !prompt.executableKnown
                        text: qsTr("The operating system did not expose this program's executable. Protected applications can hide it. Its program name and safety have not been verified.")
                        font.bold: true
                    }
                    RequestText {
                        visible: prompt.application.length > 0
                        text: qsTr("Application reported by the portal: %1").arg(prompt.application)
                    }
                    RequestText {
                        objectName: "keyringTarget"
                        text: (prompt.confirming ? qsTr("Saved item label: %1") : qsTr("Keyring label: %1")).arg(prompt.label)
                    }

                    SectionTitle { Layout.topMargin: Tk.Theme.space.sm; text: qsTr("What approval allows") }
                    RequestText { objectName: "keyringAccessScope"; text: prompt.scope }

                    Tk.Button {
                        id: detailsToggle
                        objectName: "keyringDetailsToggle"
                        Layout.alignment: Qt.AlignLeft
                        variant: "ghost"
                        small: true
                        text: root.detailsOpen ? qsTr("Hide details") : qsTr("Show details (parent processes)")
                        Accessible.description: qsTr("Parent processes of the requesting program")
                        onClicked: root.detailsOpen = !root.detailsOpen
                    }
                    ColumnLayout {
                        id: details
                        objectName: "keyringDetails"
                        Layout.fillWidth: true
                        visible: root.detailsOpen
                        spacing: Tk.Theme.space.sm
                        SectionTitle { text: qsTr("Parent processes (observed context)") }
                        RequestText { objectName: "keyringParentContext"; text: prompt.parentContext }
                        RequestText {
                            text: qsTr("These details come from the session bus and operating system. They do not verify the program's safety or the agent's intent.")
                        }
                    }

                    PasswordField {
                        id: oldPassword
                        scrollView: scroll
                        objectName: "keyringOldPasswordField"
                        visible: prompt.reviewed && prompt.changing
                        placeholderText: qsTr("Current password")
                        Accessible.name: qsTr("Current keyring password")
                        onAccepted: password.forceActiveFocus()
                    }
                    PasswordField {
                        id: password
                        scrollView: scroll
                        objectName: "keyringPasswordField"
                        visible: prompt.reviewed && !prompt.confirming
                        placeholderText: prompt.changing ? qsTr("New password") : qsTr("Keyring password")
                        Accessible.name: qsTr("Keyring password")
                        onAccepted: {
                            if (prompt.creation || prompt.changing) confirmation.forceActiveFocus()
                            else if (prompt.offersSignInPassword) signInPassword.forceActiveFocus()
                            else prompt.approve(text, "")
                        }
                    }
                    PasswordField {
                        id: confirmation
                        scrollView: scroll
                        objectName: "keyringConfirmationField"
                        visible: prompt.reviewed && (prompt.creation || prompt.changing)
                        placeholderText: qsTr("Confirm password")
                        Accessible.name: qsTr("Confirm keyring password")
                        onAccepted: prompt.approve(password.text, text, oldPassword.text)
                    }
                    // ADR-0467: optional. Typed text is acted on only if the daemon finds it equal to
                    // the sign-in password it observed; leaving it empty just unlocks the keyring.
                    PasswordField {
                        id: signInPassword
                        scrollView: scroll
                        objectName: "keyringSignInField"
                        visible: prompt.reviewed && prompt.offersSignInPassword
                        placeholderText: qsTr("Your sign-in password")
                        Accessible.name: qsTr("Your sign-in password (optional)")
                        Accessible.description: qsTr("Optional. Type it to make your keyring unlock when you sign in.")
                        onAccepted: prompt.approve(password.text, "", "", text)
                    }
                    RequestText { text: prompt.status; visible: text.length > 0 }
                }
            }

            RowLayout {
                id: footer
                Layout.alignment: Qt.AlignRight
                Tk.Button {
                    id: denyButton
                    objectName: "keyringDenyButton"
                    text: qsTr("Deny request")
                    onClicked: prompt.cancel()
                }
                Tk.Button {
                    id: reviewButton
                    objectName: "keyringReviewButton"
                    visible: !prompt.reviewed
                    enabled: prompt.requesterKnown
                    text: prompt.requesterKnown && !prompt.executableKnown ? qsTr("Continue without executable identity") : qsTr("Continue")
                    onClicked: { if (prompt.review()) root.focusInitialField() }
                }
                Tk.Button {
                    id: approveButton
                    objectName: "keyringApproveButton"
                    visible: prompt.reviewed
                    text: prompt.confirming ? qsTr("Delete item") : prompt.changing ? qsTr("Change password") : prompt.revealing ? qsTr("Reveal secret") : prompt.creation ? qsTr("Create keyring") : qsTr("Unlock keyring")
                    enabled: prompt.reviewed && (prompt.confirming || password.length > 0 && (!(prompt.creation || prompt.changing) || confirmation.length > 0) && (!prompt.changing || oldPassword.length > 0))
                    onClicked: prompt.approve(password.text, confirmation.text, oldPassword.text, signInPassword.text)
                }
            }
        }
    }
    Connections {
        target: prompt
        function onClearFields() { oldPassword.clear(); password.clear(); confirmation.clear(); signInPassword.clear(); root.focusInitialField() }
    }
}
