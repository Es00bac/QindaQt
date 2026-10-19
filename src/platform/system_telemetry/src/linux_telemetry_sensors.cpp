// SPDX-License-Identifier: LGPL-3.0-or-later
#include "linux_telemetry_p.h"
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
namespace QindaQt::Platform::Telemetry {
namespace {
QStringList directories(const QString &root) {
  return QDir(root).entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name).mid(0, 128);
}
void numeric(QVariantMap *map, const QString &key, const QString &path, double divisor = 1.0) {
  if (const auto n = readUnsigned(path)) {
    const auto value = double(*n) / divisor;
    if (key.endsWith(QLatin1String("Celsius")) && value > 200.0) return;
    if (key == QLatin1String("cpuFrequencyMHz") && (value <= 0 || value > 20000.0)) return;
    map->insert(key, value);
  }
}
}
SensorReader::SensorReader(const QString &sys, bool batteryViaSysfs) {
  for (const auto &hw : directories(sys + "/class/hwmon")) {
    const auto dir = sys + "/class/hwmon/" + hw;
    const auto name = readBounded(dir + "/name", 128).trimmed();
    if (m_cpuTemperature.isEmpty() && (name == "k10temp" || name == "coretemp" || name == "cpu_thermal"))
      if (QFileInfo::exists(dir + "/temp1_input")) m_cpuTemperature = dir + "/temp1_input";
  }
  m_cpuFrequency = sys + "/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq";
  for (const auto &card : directories(sys + "/class/drm")) {
    if (!QRegularExpression(QStringLiteral("^card[0-9]+$")).match(card).hasMatch()) continue;
    const auto dir = sys + "/class/drm/" + card + "/device";
    if (!QFileInfo::exists(dir)) continue;
    const auto vendor = readBounded(dir + "/vendor", 128).trimmed();
    QString name = vendor == "0x1002" ? QStringLiteral("AMD")
                 : vendor == "0x8086" ? QStringLiteral("Intel")
                 : vendor == "0x10de" ? QStringLiteral("NVIDIA") : QStringLiteral("GPU");
    QString temperature;
    for (const auto &hw : directories(dir + "/hwmon")) {
      const auto candidate = dir + "/hwmon/" + hw + "/temp1_input";
      if (QFileInfo::exists(candidate)) { temperature = candidate; break; }
    }
    m_gpus.append({name + QStringLiteral(" · ") + card, dir, temperature});
    if (m_gpus.size() >= 8) break;
  }
  if (batteryViaSysfs) for (const auto &battery : directories(sys + "/class/power_supply")) {
    const auto dir = sys + "/class/power_supply/" + battery;
    if (readBounded(dir + "/type", 128).trimmed() != "Battery" ||
        readBounded(dir + "/scope", 128).trimmed() == "Device") continue;
    if (readUnsigned(dir + "/capacity")) { m_battery = dir; break; }
  }
}
QVariantMap SensorReader::sample() const {
  QVariantMap values;
  if (!m_cpuTemperature.isEmpty()) numeric(&values, "cpuTemperatureCelsius", m_cpuTemperature, 1000.0);
  numeric(&values, "cpuFrequencyMHz", m_cpuFrequency, 1000.0);
  QVariantList gpus;
  for (const auto &gpu : m_gpus) {
    QVariantMap row{{"name", gpu.name}};
    if (const auto busy = readUnsigned(gpu.directory + "/gpu_busy_percent"); busy && *busy <= 100)
      row.insert("usagePercent", double(*busy));
    if (!gpu.temperature.isEmpty()) numeric(&row, "temperatureCelsius", gpu.temperature, 1000.0);
    for (const auto &[key, file] : {std::pair{"memoryUsedBytes", "mem_info_vram_used"},
        {"memoryTotalBytes", "mem_info_vram_total"}, {"sharedMemoryUsedBytes", "mem_info_gtt_used"}})
      if (const auto n = readUnsigned(gpu.directory + "/" + file)) row.insert(key, QVariant::fromValue(*n));
    gpus.append(row);
  }
  values.insert("gpus", gpus);
  if (!m_battery.isEmpty()) {
    if (const auto n = readUnsigned(m_battery + "/capacity"); n && *n <= 100) values.insert("batteryPercent", double(*n));
    values.insert("batteryState", QString::fromUtf8(readBounded(m_battery + "/status", 128).trimmed()));
    if (const auto n = readUnsigned(m_battery + "/power_now")) values.insert("batteryPowerWatts", double(*n) / 1000000.0);
    else {
      const auto voltage = readUnsigned(m_battery + "/voltage_now"), current = readUnsigned(m_battery + "/current_now");
      if (voltage && current) values.insert("batteryPowerWatts", double(*voltage) * double(*current) / 1.0e12);
    }
  }
  return values;
}
}
