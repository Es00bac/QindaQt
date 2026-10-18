// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qindaqt/screensaver_animation/scene_residency.h>

namespace QindaQt::Animation {
SceneResidency::SceneResidency(QObject *parent) : QObject(parent) {}
QStringList SceneResidency::keys() const { return {m_keys[0],m_keys[1]}; }
int SceneResidency::shownSlot() const { return m_shown; }
int SceneResidency::requestedSlot() const { return m_requested; }
QString SceneResidency::shownKey() const { return m_shown<0 ? QString{} : m_keys[size_t(m_shown)]; }
bool SceneResidency::currentReady() const {
  return m_shown==m_requested && m_keys[size_t(m_requested)]==m_current && m_ready[size_t(m_requested)];
}
void SceneResidency::assign(int slot, const QString &key) {
  const auto i=size_t(slot);
  if (m_keys[i]==key) return;
  m_keys[i]=key; m_ready[i]=false;
}
void SceneResidency::settle() {
  const auto i=size_t(m_requested);
  if (m_keys[i]!=m_current || !m_ready[i]) return;
  m_shown=m_requested;
  // AGENT-GUARD: never evict the retained picture to prefetch a third asset.
  // The old slot becomes available only after the requested image is decoded.
  assign(1-m_shown,m_next==m_current ? QString{} : m_next);
}
void SceneResidency::request(const QString &current, const QString &next) {
  if (current.isEmpty() || current.size()>256 || next.size()>256 ||
      (m_current==current && m_next==next)) return;
  m_current=current; m_next=next;
  if (m_keys[0]==current) m_requested=0;
  else if (m_keys[1]==current) m_requested=1;
  else {
    m_requested=m_shown<0 ? 0 : 1-m_shown;
    assign(m_requested,current);
  }
  settle(); Q_EMIT changed();
}
void SceneResidency::available(int slot, const QString &key, bool ready) {
  if (slot<0 || slot>1 || key.isEmpty() || m_keys[size_t(slot)]!=key || m_ready[size_t(slot)]==ready) return;
  m_ready[size_t(slot)]=ready;
  settle(); Q_EMIT changed();
}
}
