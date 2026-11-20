// SPDX-License-Identifier: GPL-3.0-or-later
// Private-native DescribeScene/rename-tab checks, split from native_probe.cpp
// to keep each translation unit cohesive and under the size budget.
#pragma once
#include <QJsonObject>
#include <QStringList>
#include <QVariantList>
// The probe owns the synthetic Voice1 name, so it is the provider: its own
// widgets must be absent from DescribeScene and helper processes supply the
// listed windows. The harness exposes only what the checks need.
class SceneHarness {
public:
  virtual ~SceneHarness() = default;
  virtual QJsonObject commandCall(const QString &method,
                                  QVariantList args = {}) = 0;
  virtual QJsonObject submit(const QString &op, QJsonObject args = {},
                             QJsonObject target = {}) = 0;
  virtual QJsonObject window(const QString &title) = 0;
  virtual void setConsent(bool enabled) = 0;
};
// Reports failures through QTest; callers must check QTest::currentTestFailed.
void runSceneChecks(SceneHarness &h, const QStringList &providerTitles);
