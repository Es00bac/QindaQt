// SPDX-License-Identifier: LGPL-3.0-or-later
#include "qindaqt/design_tokens/density.h"

#include <QStringList>

#include <algorithm>
#include <cmath>

namespace QindaQt::DesignTokens::Density {
namespace {

constexpr double kReferenceBodyPoints = 10.0;

} // namespace

bool isKnown(const QString &id)
{
    return id == QLatin1String("compact") || id == QLatin1String("standard")
        || id == QLatin1String("comfortable") || id == QLatin1String("spacious");
}

QString normalized(const QString &id)
{
    return isKnown(id) ? id : QString::fromLatin1(defaultId);
}

double factor(const QString &id)
{
    if (id == QLatin1String("compact")) {
        return 0.85;
    }
    if (id == QLatin1String("comfortable")) {
        return 1.15;
    }
    if (id == QLatin1String("spacious")) {
        return 1.3;
    }
    return 1.0;
}

QVariantMap scaledSpace(const QVariantMap &space, const QString &id)
{
    const double scale = factor(id);
    if (scale == 1.0) {
        return space;
    }
    QVariantMap result;
    for (auto it = space.constBegin(); it != space.constEnd(); ++it) {
        result.insert(it.key(), it.value().toDouble() * scale);
    }
    return result;
}

QVariantMap sizeMetrics(const QString &id, double bodyPointSize)
{
    const double textGrowth = std::max(1.0, bodyPointSize / kReferenceBodyPoints);
    const double scale = factor(id) * textGrowth;
    const auto metric = [scale](double literal) { return std::round(literal * scale); };
    return {{QStringLiteral("control"), metric(40.0)},
            {QStringLiteral("compactControl"), metric(32.0)},
            {QStringLiteral("row"), metric(32.0)},
            {QStringLiteral("icon"), metric(16.0)},
            {QStringLiteral("largeIcon"), metric(24.0)}};
}

} // namespace QindaQt::DesignTokens::Density
