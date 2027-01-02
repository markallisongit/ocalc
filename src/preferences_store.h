#pragma once

#include <QString>

#include "unit_converter.h"

struct AppPreferences {
    int mode = 0;
    UnitConverter::State converter;

    bool operator==(const AppPreferences &other) const {
        return mode == other.mode && converter.category == other.converter.category
               && converter.from == other.converter.from && converter.to == other.converter.to
               && converter.reverse == other.converter.reverse;
    }
    bool operator!=(const AppPreferences &other) const { return !(*this == other); }
};

class PreferencesStore {
public:
    explicit PreferencesStore(QString path = {});

    AppPreferences load() const;
    void save(const AppPreferences &prefs) const;

private:
    QString m_path;
};
