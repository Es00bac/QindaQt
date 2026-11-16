// SPDX-License-Identifier: LGPL-3.0-or-later
#include "qindaqt/shell_layout/panel_text_growth.h"

#include <QtGlobal>

#include <algorithm>
#include <cmath>

namespace QindaQt::ShellLayout {

namespace {
// AGENT-GUARD: keep equal to the upper thickness bound in profile_validation.cpp;
// the solver re-validates every panel and rejects a thickness outside it.
constexpr int MaximumThickness = 192;
}

double PanelTextGrowth::factor(double basePointSize, double textScale)
{
    const double body = basePointSize * textScale;
    if (!std::isfinite(body) || body <= 0.0) {
        return 1.0;
    }
    return std::max(1.0, body / referencePointSize);
}

int PanelTextGrowth::effectiveThickness(int authored, double growth)
{
    if (!std::isfinite(growth) || growth <= 1.0) {
        return authored;
    }
    const double grown = std::round(static_cast<double>(authored) * growth);
    return std::clamp(static_cast<int>(std::min(grown, 1.0e6)), authored,
                      std::max(authored, MaximumThickness));
}

QVector<Profiles::PanelSpec>
PanelTextGrowth::apply(const QVector<Profiles::PanelSpec> &panels, double growth)
{
    QVector<Profiles::PanelSpec> result = panels;
    for (auto &panel : result) {
        panel.thickness = effectiveThickness(panel.thickness, growth);
    }
    return result;
}

} // namespace QindaQt::ShellLayout
