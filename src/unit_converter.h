#pragma once

#include <QString>
#include <QStringList>

class UnitConverter {
public:
    struct State {
        int category = 0;
        int from = 0;
        int to = 1;
        bool reverse = false;
    };

    static int categoryCount();
    static QStringList categoryNames();

    int category() const { return m_category; }
    int from() const { return m_from; }
    int to() const { return m_to; }
    bool reverse() const { return m_reverse; }
    bool hasError() const { return m_error; }
    State state() const { return {m_category, m_from, m_to, m_reverse}; }

    QStringList unitSymbols() const;
    QStringList unitNames() const;
    QString display() const;
    QString output() const;

    // Applies persisted or external state, clamping out-of-range indices and
    // guaranteeing from != to.
    void applyState(const State &state);

    // Returns true when state changed.
    bool setCategory(int index);
    bool setFrom(int index);
    bool setTo(int index);
    void swap();
    bool editSide(bool bottom);

    void press(const QString &key);
    void setValue(double value);

private:
    bool setUnit(int &target, int &other, int index);
    double converted() const;
    void enter(double value);

    int m_category = 0;
    int m_from = 0;
    int m_to = 1;
    bool m_reverse = false;
    QString m_entry = QStringLiteral("0");
    bool m_typing = false;
    bool m_error = false;
};
