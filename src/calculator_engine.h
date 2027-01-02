#pragma once

#include <QString>
#include <QVector>

class CalculatorEngine {
public:
    enum Mode {
        Standard = 0,
        Scientific = 1,
    };

    struct HistoryEntry {
        QString expression;
        QString result;
        QString rawValue;
    };

    QString display(Mode mode) const;
    QString expression(Mode mode) const;
    bool hasError(Mode mode) const { return m_states[mode].error; }
    bool degrees() const { return m_degrees; }
    bool stored() const { return m_stored; }
    const QVector<HistoryEntry> &history() const { return m_history; }

    void toggleAngleUnit();
    void clearHistory();
    bool recall(Mode mode, int index);
    void setValue(Mode mode, double value);
    void press(Mode mode, const QString &key);

private:
    struct Step {
        double left = 0;
        QString op;
    };
    struct State {
        QString entry = QStringLiteral("0");
        QString caption;
        QVector<Step> pending;
        bool typing = false;
        bool waiting = false;
        bool error = false;
        Step repeat{0, {}};
    };

    void enter(State &state, double value);

    State m_states[2];
    bool m_degrees = true;
    double m_memory = 0;
    bool m_stored = false;
    QVector<HistoryEntry> m_history;
};
