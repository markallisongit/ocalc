#include "preferences_store.h"

#include <QSettings>
#include <utility>

namespace {

int readInt(const QSettings &settings, const QString &key, int fallback) {
    bool ok = false;
    const int value = settings.value(key, fallback).toInt(&ok);
    return ok ? value : fallback;
}

} // namespace

PreferencesStore::PreferencesStore(QString path) : m_path(std::move(path)) {}

AppPreferences PreferencesStore::load() const {
    AppPreferences prefs;
    if (m_path.isEmpty())
        return prefs;
    QSettings settings(m_path, QSettings::IniFormat);
    prefs.mode = readInt(settings, QStringLiteral("mode"), 0);
    prefs.converter.category = readInt(settings, QStringLiteral("category"), 0);
    prefs.converter.from = readInt(settings, QStringLiteral("from"), 0);
    prefs.converter.to = readInt(settings, QStringLiteral("to"), 1);
    prefs.converter.reverse = settings.value(QStringLiteral("reverse"), false).toBool();
    return prefs;
}

void PreferencesStore::save(const AppPreferences &prefs) const {
    if (m_path.isEmpty())
        return;
    QSettings settings(m_path, QSettings::IniFormat);
    settings.setValue(QStringLiteral("mode"), prefs.mode);
    settings.setValue(QStringLiteral("category"), prefs.converter.category);
    settings.setValue(QStringLiteral("from"), prefs.converter.from);
    settings.setValue(QStringLiteral("to"), prefs.converter.to);
    settings.setValue(QStringLiteral("reverse"), prefs.converter.reverse);
}
