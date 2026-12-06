// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <QString>

#include <optional>

namespace QindaQt::Applets {

enum class EntryPointKind {
    Builtin,
    Qml,
    Executable,
};

enum class PlacementZone {
    PanelStart,
    PanelCenter,
    PanelEnd,
    PanelFill,
    Desktop,
};

enum class Orientation {
    Horizontal,
    Vertical,
};

enum class Capability {
    ApplicationLaunch,
    WindowRead,
    WindowActivate,
    WindowManage,
    GlobalMenuRead,
    StatusItemRead,
    StatusItemActivate,
    NotificationRead,
    AudioRead,
    AudioControl,
    PowerRead,
    PowerControl,
    ClipboardRead,
    ClipboardWrite,
    BluetoothRead,
    BluetoothControl,
    SmartLightRead,
    SmartLightControl,
    VoiceRead,
    VoiceControl,
    StreamingRead,
    StreamingControl,
    DisplayRead,
    DisplayControl,
    SettingsRead,
    // Public Network1 truth and admitted mutations (ADR-0258).
    NetworkRead,
    NetworkControl,
    // Read-only bounded provider metrics; preserve prior capability ordinals.
    AgentUsageRead,
    // Public Firewall1 headline/alert truth (ADR-0431). Read-only by design:
    // the Firewall applet never changes the firewall, so there is no
    // SecurityControl token.
    SecurityRead,
    // Paired-phone status and pairing/ring control over public Link1
    // (ADR-0437). Control covers ConfirmPairing, Ring and Unpair.
    PhoneRead,
    PhoneControl,
    // Default-keyring lock state, and Lock / Unlock of it, over the standard
    // Secret Service (ADR-0467 top-bar indicator). Read never returns a secret;
    // Control covers Lock and the Unlock prompt flow only.
    KeyringRead,
    KeyringControl,
};

struct EntryPoint final {
    EntryPointKind kind = EntryPointKind::Builtin;
    QString value;

    bool operator==(const EntryPoint &) const = default;
};

struct AxisSizing final {
    int minimum = 0;
    int preferred = 0;
    std::optional<int> maximum;
    bool stretch = false;

    bool operator==(const AxisSizing &) const = default;
};

struct SizingConstraints final {
    AxisSizing mainAxis;
    AxisSizing crossAxis;

    bool operator==(const SizingConstraints &) const = default;
};

[[nodiscard]] QString toString(EntryPointKind value);
[[nodiscard]] QString toString(PlacementZone value);
[[nodiscard]] QString toString(Orientation value);
[[nodiscard]] QString toString(Capability value);

[[nodiscard]] std::optional<EntryPointKind> entryPointKindFromString(const QString &value);
[[nodiscard]] std::optional<PlacementZone> placementZoneFromString(const QString &value);
[[nodiscard]] std::optional<Orientation> orientationFromString(const QString &value);
[[nodiscard]] std::optional<Capability> capabilityFromString(const QString &value);

} // namespace QindaQt::Applets
