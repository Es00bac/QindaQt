// SPDX-License-Identifier: GPL-3.0-or-later
#include <qindaqt/session/native_sleep/sleep_service.h>
#include <qindaqt/session/native_sleep/preferred_sleep_mode.h>
#include <QPointer>
#include <memory>
namespace QindaQt::Session::NativeSleep {
void SleepService::queryCapabilities(quint64 id) {
  struct Query {
    QVariantMap values;
    int pending = 4;
    std::optional<SleepMode> preferred;
    QString stamp;
  };
  auto result = std::make_shared<Query>();
  if (m_preferred) { result->preferred = m_preferred->mode(); result->stamp = m_preferred->stamp(); }
  const auto generation = m_generation;
  for (const auto mode : {SleepMode::Suspend, SleepMode::Hibernate, SleepMode::HybridSleep, SleepMode::SuspendThenHibernate}) {
    m_coordinator.queryCapability(mode, [self = QPointer<SleepService>(this), result, id, generation, mode](bool capable) {
      if (!self || !self->m_started || self->m_generation != generation || !self->m_queries.contains(id)) return;
      result->values.insert(modeToken(mode), capable);
      if (--result->pending != 0) return;
      if (!self->m_coordinator.canSuspend()) for (auto it=result->values.begin();it!=result->values.end();++it) it.value()=false;
      const bool preferredCurrent = self->m_preferred && result->preferred &&
          self->m_preferred->stamp() == result->stamp;
      result->values.insert(QStringLiteral("sleep"), preferredCurrent && result->values.value(modeToken(*result->preferred)).toBool());
      self->finishCapabilities(id, result->values);
    });
  }
}
void SleepService::finishCapabilities(quint64 id, const QVariantMap &values) {
  const auto it = m_queries.find(id);
  if (it == m_queries.end()) return;
  const auto message = it.value(); m_queries.erase(it);
  m_bus.send(message.createReply(QVariant(values)));
}
}
