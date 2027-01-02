#pragma once

#include <QObject>
#include <QStringList>
#include <QVariantList>

#include "calculator_engine.h"
#include "preferences_store.h"
#include "unit_converter.h"

class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(int mode READ mode NOTIFY changed)
    Q_PROPERTY(QString display READ display NOTIFY changed)
    Q_PROPERTY(QString expression READ expression NOTIFY changed)
    Q_PROPERTY(bool degrees READ degrees NOTIFY changed)
    Q_PROPERTY(bool stored READ stored NOTIFY changed)
    Q_PROPERTY(QVariantList history READ history NOTIFY changed)
    Q_PROPERTY(QStringList categories READ categories NOTIFY unitsChanged)
    Q_PROPERTY(int category READ category NOTIFY changed)
    Q_PROPERTY(int from READ from NOTIFY changed)
    Q_PROPERTY(int to READ to NOTIFY changed)
    Q_PROPERTY(QStringList units READ units NOTIFY unitsChanged)
    Q_PROPERTY(bool reverse READ reverse NOTIFY changed)
    Q_PROPERTY(QStringList names READ names NOTIFY unitsChanged)
    Q_PROPERTY(QString output READ output NOTIFY changed)

public:
    enum Mode {
        Standard = 0,
        Scientific = 1,
        Convert = 2,
    };

    explicit Backend(const QString &settingsPath = {}, QObject *parent = nullptr);

    int mode() const { return m_mode; }
    QString display() const;
    QString expression() const;
    bool degrees() const { return m_calculator.degrees(); }
    bool stored() const { return m_calculator.stored(); }
    QVariantList history() const;
    QStringList categories() const { return UnitConverter::categoryNames(); }
    int category() const { return m_converter.category(); }
    int from() const { return m_converter.from(); }
    int to() const { return m_converter.to(); }
    QStringList units() const { return m_converter.unitSymbols(); }
    bool reverse() const { return m_converter.reverse(); }
    QStringList names() const { return m_converter.unitNames(); }
    QString output() const { return m_converter.output(); }

    Q_INVOKABLE void setMode(int mode);
    Q_INVOKABLE void setCategory(int index);
    Q_INVOKABLE void setFromUnit(int index);
    Q_INVOKABLE void setToUnit(int index);
    Q_INVOKABLE void swapUnits();
    Q_INVOKABLE void editSide(bool bottom);
    Q_INVOKABLE void toggleAngleUnit();
    Q_INVOKABLE void clearHistory();
    Q_INVOKABLE void press(const QString &key);
    Q_INVOKABLE void copy();
    Q_INVOKABLE void paste();
    Q_INVOKABLE void recall(int index);

signals:
    void changed();
    void unitsChanged();

private:
    CalculatorEngine::Mode calcMode() const;
    AppPreferences currentPreferences() const;
    void persistIfChanged();

    Mode m_mode = Standard;
    CalculatorEngine m_calculator;
    UnitConverter m_converter;
    PreferencesStore m_preferences;
    AppPreferences m_lastSaved;
};
