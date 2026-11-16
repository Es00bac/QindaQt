// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <SDL3/SDL_joystick.h>
#include <QJsonObject>
#include <QMap>
#include <QPointF>
#include <memory>

struct SDL_Gamepad;

namespace QindaQt::Controllers {

// Owns one SDL handle on the runtime thread. For a mapped pad the joystick
// handle is borrowed from the gamepad. Each physical source is sampled once.
class ControllerDeviceInput {
public:
    static std::unique_ptr<ControllerDeviceInput> open(SDL_JoystickID id);
    ~ControllerDeviceInput();
    ControllerDeviceInput(const ControllerDeviceInput &) = delete;
    ControllerDeviceInput &operator=(const ControllerDeviceInput &) = delete;

    SDL_Gamepad *gamepad() const { return m_pad; }
    QString serial() const;
    QString path() const;
    quint16 vendor() const;
    quint16 product() const;
    QJsonObject description() const;
    QMap<QString, bool> buttons() const;
    QPointF stick(bool left) const;

private:
    enum class Source { Button, Hat, GamepadButton, Trigger, AxisDirection };
    struct Control {
        QString id;
        Source source;
        int index;
        int direction = 0;
    };

    ControllerDeviceInput(SDL_Gamepad *pad, SDL_Joystick *joystick, QString deviceClass);
    void inventory();
    void addUnmappedControls();
    bool pressed(const Control &control) const;

    SDL_Gamepad *m_pad;
    SDL_Joystick *m_joystick;
    QString m_class;
    QList<Control> m_controls;
    bool m_leftStick = false;
    bool m_rightStick = false;
};

} // namespace QindaQt::Controllers
