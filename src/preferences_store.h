#pragma once

#include <QString>

struct AppPreferences {
    int mode = 0;
    int category = 0;
    int from = 0;
    int to = 1;
    bool reverse = false;

    bool operator==(const AppPreferences &other) const {
        return mode == other.mode && category == other.category && from == other.from && to == other.to
               && reverse == other.reverse;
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
