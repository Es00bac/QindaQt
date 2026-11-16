// SPDX-License-Identifier: LGPL-3.0-or-later
#include "qindaqt/shell_surface/notification_surface_layout.h"

#include <algorithm>
#include <cmath>

namespace QindaQt::ShellSurface {
namespace {

constexpr int DesiredPopupWidth = 400;
constexpr int PopupHeaderHeight = 38;
constexpr int PopupCardHeight = 146;
constexpr int MaximumVisiblePopups = 3;
constexpr QSize DesiredCenterSize{440, 640};
constexpr int MinimumSurfaceWidth = 240;
constexpr int MinimumCenterWidth = 384;
constexpr int MinimumCenterHeight = 240;

bool validMargins(const QMargins &margins)
{
    return margins.left() >= 0 && margins.top() >= 0 && margins.right() >= 0 &&
        margins.bottom() >= 0 && margins.left() <= 4'096 &&
        margins.top() <= 4'096 && margins.right() <= 4'096 &&
        margins.bottom() <= 4'096;
}

int grown(int authored, double growth)
{
    return std::isfinite(growth) && growth > 1.0
        ? static_cast<int>(std::lround(authored * std::min(growth, 8.0)))
        : authored;
}

QSize availableSize(const QSize &output, const QMargins &margins)
{
    return {output.width() - margins.left() - margins.right(),
            output.height() - margins.top() - margins.bottom()};
}

} // namespace

NotificationSurfaceLayoutResult NotificationSurfaceLayoutPlanner::plan(
    const QSize &logicalOutputSize, const QMargins &popupMargins,
    const QMargins &centerMargins, int popupCount, double textGrowth)
{
    if (logicalOutputSize.width() <= 0 || logicalOutputSize.height() <= 0 ||
        logicalOutputSize.width() > 16'384 ||
        logicalOutputSize.height() > 16'384 || !validMargins(popupMargins) ||
        !validMargins(centerMargins) || popupCount < 0 || popupCount > 32) {
        return {{}, QStringLiteral("notification layout input is invalid")};
    }
    const QSize popupAvailable = availableSize(logicalOutputSize, popupMargins);
    const QSize centerAvailable = availableSize(logicalOutputSize, centerMargins);
    const int visibleCount =
        popupCount == 0 ? 0 : std::clamp(popupCount, 1, MaximumVisiblePopups);
    // AGENT-CONTRACT: the runtime maps a header-only popup surface for busy
    // and error feedback. A zero popup count must therefore remain a valid
    // plan without reserving an invisible card-height region.
    const int headerHeight = grown(PopupHeaderHeight, textGrowth);
    const int cardHeight = grown(PopupCardHeight, textGrowth);
    const int desiredPopupHeight = headerHeight + cardHeight * visibleCount;
    const int minimumPopupHeight =
        visibleCount == 0 ? headerHeight : headerHeight + cardHeight;
    if (popupAvailable.width() < MinimumSurfaceWidth ||
        popupAvailable.height() < minimumPopupHeight ||
        centerAvailable.width() < MinimumCenterWidth ||
        centerAvailable.height() < MinimumCenterHeight) {
        return {{}, QStringLiteral("logical output is too small for notifications")};
    }
    return {NotificationSurfaceLayout{
                .popupSize =
                    {std::min(grown(DesiredPopupWidth, textGrowth), popupAvailable.width()),
                     std::min(desiredPopupHeight, popupAvailable.height())},
                .centerSize =
                    {std::min(grown(DesiredCenterSize.width(), textGrowth),
                              centerAvailable.width()),
                     std::min(grown(DesiredCenterSize.height(), textGrowth),
                              centerAvailable.height())},
                .visiblePopupCount = visibleCount},
            {}};
}

} // namespace QindaQt::ShellSurface
