// SPDX-License-Identifier: GPL-3.0-or-later
#include "controller_device_p.h"
#include "qindaqt/controllers/controller_policy.h"

#include <SDL3/SDL_gamepad.h>
#include <QJsonArray>
#include <QSet>
#include <algorithm>
#include <array>

namespace QindaQt::Controllers {
namespace {
constexpr std::array hatValues{SDL_HAT_UP, SDL_HAT_RIGHTUP, SDL_HAT_RIGHT, SDL_HAT_RIGHTDOWN,
                               SDL_HAT_DOWN, SDL_HAT_LEFTDOWN, SDL_HAT_LEFT, SDL_HAT_LEFTUP};

QString gamepadFamily(SDL_GamepadType type) {
    if (type == SDL_GAMEPAD_TYPE_XBOX360 || type == SDL_GAMEPAD_TYPE_XBOXONE) return "xbox";
    if (type == SDL_GAMEPAD_TYPE_PS5) return "dualsense";
    if (type == SDL_GAMEPAD_TYPE_PS3 || type == SDL_GAMEPAD_TYPE_PS4) return "playstation";
    if (type >= SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO && type <= SDL_GAMEPAD_TYPE_GAMECUBE) return "nintendo";
    return "generic";
}

QString faceLabel(SDL_Gamepad *pad, SDL_GamepadButton button) {
    switch (SDL_GetGamepadButtonLabel(pad, button)) {
    case SDL_GAMEPAD_BUTTON_LABEL_A: return "A";
    case SDL_GAMEPAD_BUTTON_LABEL_B: return "B";
    case SDL_GAMEPAD_BUTTON_LABEL_X: return "X";
    case SDL_GAMEPAD_BUTTON_LABEL_Y: return "Y";
    case SDL_GAMEPAD_BUTTON_LABEL_CROSS: return "Cross";
    case SDL_GAMEPAD_BUTTON_LABEL_CIRCLE: return "Circle";
    case SDL_GAMEPAD_BUTTON_LABEL_SQUARE: return "Square";
    case SDL_GAMEPAD_BUTTON_LABEL_TRIANGLE: return "Triangle";
    default: return {};
    }
}

QString deviceClass(SDL_JoystickID id) {
    const auto type = SDL_GetJoystickTypeForID(id);
    const auto name = QString::fromUtf8(SDL_GetJoystickNameForID(id));
    const auto vendor = SDL_GetJoystickVendorForID(id);
    const auto product = SDL_GetJoystickProductForID(id);
    if (type == SDL_JOYSTICK_TYPE_FLIGHT_STICK
        || (vendor == 0x044f && (product == 0xb10a || name.contains("T.16000", Qt::CaseInsensitive)
                               || name.contains("T.Flight", Qt::CaseInsensitive)))) return "flight-stick";
    if (type == SDL_JOYSTICK_TYPE_ARCADE_STICK || name.contains("Legends Gamer", Qt::CaseInsensitive)
        || name.contains("Arcade Controller", Qt::CaseInsensitive)
        || name.startsWith("Control deck", Qt::CaseInsensitive)
        || (vendor == 0x0838 && product == 0x8918)) return "arcade-stick";
    if (SDL_IsGamepad(id)) return "gamepad";
    if (type == SDL_JOYSTICK_TYPE_UNKNOWN || type == SDL_JOYSTICK_TYPE_GAMEPAD) return "joystick";
    return {};
}
} // namespace

std::unique_ptr<ControllerDeviceInput> ControllerDeviceInput::open(SDL_JoystickID id) {
    const auto kind = deviceClass(id);
    if (kind.isEmpty()) return {};
    // A flight stick's numbered buttons are its native controls. Other
    // mapped devices keep their standard IDs and expose only unused sources.
    const bool mapped = SDL_IsGamepad(id) && kind != "flight-stick";
    SDL_Gamepad *pad = mapped ? SDL_OpenGamepad(id) : nullptr;
    if (mapped && !pad) return {};
    SDL_Joystick *joystick = pad ? SDL_GetGamepadJoystick(pad) : SDL_OpenJoystick(id);
    if (!joystick) {
        if (pad) SDL_CloseGamepad(pad);
        return {};
    }
    auto input = std::unique_ptr<ControllerDeviceInput>(new ControllerDeviceInput(pad, joystick, kind));
    if (!pad && kind == "joystick" && SDL_GetNumJoystickAxes(joystick) < 2
        && SDL_GetNumJoystickHats(joystick) == 0 && SDL_GetNumJoystickButtons(joystick) < 4) return {};
    if (input->m_controls.isEmpty() && (!pad || !SDL_GetNumGamepadTouchpads(pad))) return {};
    return input;
}

ControllerDeviceInput::ControllerDeviceInput(SDL_Gamepad *pad, SDL_Joystick *joystick, QString deviceClass)
    : m_pad(pad), m_joystick(joystick), m_class(std::move(deviceClass)) {
    inventory();
}

ControllerDeviceInput::~ControllerDeviceInput() {
    if (m_pad) SDL_CloseGamepad(m_pad);
    else SDL_CloseJoystick(m_joystick);
}

QString ControllerDeviceInput::serial() const {
    return QString::fromUtf8(m_pad ? SDL_GetGamepadSerial(m_pad) : SDL_GetJoystickSerial(m_joystick));
}
QString ControllerDeviceInput::path() const {
    return QString::fromUtf8(m_pad ? SDL_GetGamepadPath(m_pad) : SDL_GetJoystickPath(m_joystick));
}
quint16 ControllerDeviceInput::vendor() const {
    return m_pad ? SDL_GetGamepadVendor(m_pad) : SDL_GetJoystickVendor(m_joystick);
}
quint16 ControllerDeviceInput::product() const {
    return m_pad ? SDL_GetGamepadProduct(m_pad) : SDL_GetJoystickProduct(m_joystick);
}

void ControllerDeviceInput::inventory() {
    if (m_pad) {
        const auto standard = buttonIds();
        const auto standardCount = standard.indexOf("lefttrigger");
        for (int i = 0; i < SDL_GAMEPAD_BUTTON_COUNT && i < standardCount; ++i) {
            if (SDL_GamepadHasButton(m_pad, static_cast<SDL_GamepadButton>(i)))
                m_controls.append({standard[i], Source::GamepadButton, i});
        }
        if (SDL_GamepadHasAxis(m_pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER))
            m_controls.append({"lefttrigger", Source::Trigger, SDL_GAMEPAD_AXIS_LEFT_TRIGGER});
        if (SDL_GamepadHasAxis(m_pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER))
            m_controls.append({"righttrigger", Source::Trigger, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER});
        m_leftStick = SDL_GamepadHasAxis(m_pad, SDL_GAMEPAD_AXIS_LEFTX) && SDL_GamepadHasAxis(m_pad, SDL_GAMEPAD_AXIS_LEFTY);
        m_rightStick = SDL_GamepadHasAxis(m_pad, SDL_GAMEPAD_AXIS_RIGHTX) && SDL_GamepadHasAxis(m_pad, SDL_GAMEPAD_AXIS_RIGHTY);
    } else if (SDL_GetNumJoystickAxes(m_joystick) >= 2) {
        if (m_class == "arcade-stick" && SDL_GetNumJoystickHats(m_joystick) == 0) {
            m_controls.append({"dpleft", Source::AxisDirection, 0, -1});
            m_controls.append({"dpright", Source::AxisDirection, 0, 1});
            m_controls.append({"dpup", Source::AxisDirection, 1, -1});
            m_controls.append({"dpdown", Source::AxisDirection, 1, 1});
        }
        m_leftStick = m_class == "flight-stick";
    }
    addUnmappedControls();
}

void ControllerDeviceInput::addUnmappedControls() {
    QSet<int> mappedButtons, mappedHats;
    if (m_pad) {
        int count = 0;
        auto *bindings = SDL_GetGamepadBindings(m_pad, &count);
        // AGENT-GUARD: a raw button can also drive a standard trigger axis.
        // An already mapped source must never run a second desktop binding.
        if (!bindings) return;
        for (int i = 0; i < count; ++i) {
            const auto &binding = *bindings[i];
            if (binding.input_type == SDL_GAMEPAD_BINDTYPE_BUTTON) mappedButtons.insert(binding.input.button);
            if (binding.input_type == SDL_GAMEPAD_BINDTYPE_HAT) mappedHats.insert(binding.input.hat.hat);
        }
        SDL_free(bindings);
    }
    const int buttons = std::min(SDL_GetNumJoystickButtons(m_joystick), MaxRawButtons);
    for (int i = 0; i < buttons; ++i)
        if (!mappedButtons.contains(i)) m_controls.append({rawButtonId(i), Source::Button, i});
    const int hats = std::min(SDL_GetNumJoystickHats(m_joystick), MaxRawHats);
    for (int i = 0; i < hats; ++i) {
        if (mappedHats.contains(i)) continue;
        for (int direction = 0; direction < HatDirections; ++direction)
            m_controls.append({rawHatId(i, direction), Source::Hat, i, direction});
    }
}

QJsonObject ControllerDeviceInput::description() const {
    const auto type = m_pad ? SDL_GetGamepadType(m_pad) : SDL_GAMEPAD_TYPE_UNKNOWN;
    const bool touchpad = m_pad && SDL_GetNumGamepadTouchpads(m_pad) > 0;
    QJsonArray buttons;
    for (const auto &control : m_controls) {
        QJsonObject row{{"id", control.id}};
        if (control.source == Source::GamepadButton && control.index <= SDL_GAMEPAD_BUTTON_NORTH)
            row["label"] = faceLabel(m_pad, static_cast<SDL_GamepadButton>(control.index));
        buttons.append(row);
    }
    if (touchpad) buttons.append(QJsonObject{{"id", "touchpad-touch"}});
    return {{"name", QString::fromUtf8(m_pad ? SDL_GetGamepadName(m_pad) : SDL_GetJoystickName(m_joystick)).left(256)},
            {"family", m_pad ? gamepadFamily(type) : QStringLiteral("joystick")},
            {"deviceClass", m_class}, {"vendor", vendor()}, {"product", product()},
            {"gamepadType", QString::fromUtf8(SDL_GetGamepadStringForType(type))},
            {"template", false}, {"buttons", buttons}, {"hasTouchpad", touchpad},
            {"hasGyro", m_pad && SDL_GamepadHasSensor(m_pad, SDL_SENSOR_GYRO)},
            {"hasRGBLed", m_pad && SDL_GetBooleanProperty(SDL_GetGamepadProperties(m_pad), SDL_PROP_GAMEPAD_CAP_RGB_LED_BOOLEAN, false)},
            {"hasLeftStick", m_leftStick}, {"hasRightStick", m_rightStick}};
}

bool ControllerDeviceInput::pressed(const Control &control) const {
    switch (control.source) {
    case Source::Button: return SDL_GetJoystickButton(m_joystick, control.index);
    case Source::Hat: return SDL_GetJoystickHat(m_joystick, control.index) == hatValues[control.direction];
    case Source::GamepadButton: return SDL_GetGamepadButton(m_pad, static_cast<SDL_GamepadButton>(control.index));
    case Source::Trigger: return SDL_GetGamepadAxis(m_pad, static_cast<SDL_GamepadAxis>(control.index)) > 20000;
    case Source::AxisDirection: return control.direction * int(SDL_GetJoystickAxis(m_joystick, control.index)) > 16384;
    }
    Q_UNREACHABLE();
}

QMap<QString, bool> ControllerDeviceInput::buttons() const {
    QMap<QString, bool> result;
    for (const auto &control : m_controls) {
        if (pressed(control)) result.insert(control.id, true);
    }
    return result;
}

QPointF ControllerDeviceInput::stick(bool left) const {
    if (left ? !m_leftStick : !m_rightStick) return {};
    if (!m_pad)
        return {double(SDL_GetJoystickAxis(m_joystick, 0)) / 32768.0,
                double(SDL_GetJoystickAxis(m_joystick, 1)) / 32768.0};
    const auto x = left ? SDL_GAMEPAD_AXIS_LEFTX : SDL_GAMEPAD_AXIS_RIGHTX;
    const auto y = left ? SDL_GAMEPAD_AXIS_LEFTY : SDL_GAMEPAD_AXIS_RIGHTY;
    return {double(SDL_GetGamepadAxis(m_pad, x)) / 32768.0, double(SDL_GetGamepadAxis(m_pad, y)) / 32768.0};
}

} // namespace QindaQt::Controllers
