#include "backend.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QVariantMap>
#include <cmath>

Backend::Backend(const QString &settingsPath, QObject *parent)
    : QObject(parent), m_preferences(settingsPath) {
    const AppPreferences loaded = m_preferences.load();
    if (loaded.mode >= Standard && loaded.mode <= Convert)
        m_mode = loaded.mode;
    m_converter.applyState({loaded.category, loaded.from, loaded.to, loaded.reverse});
    m_lastSaved = currentPreferences();
}

CalculatorEngine::Mode Backend::calcMode() const {
    return m_mode == Scientific ? CalculatorEngine::Scientific : CalculatorEngine::Standard;
}

AppPreferences Backend::currentPreferences() const {
    const auto conv = m_converter.state();
    return {m_mode, conv.category, conv.from, conv.to, conv.reverse};
}

void Backend::persistIfChanged() {
    const AppPreferences now = currentPreferences();
    if (now == m_lastSaved)
        return;
    m_preferences.save(now);
    m_lastSaved = now;
}

QString Backend::display() const {
    return m_mode == Convert ? m_converter.display() : m_calculator.display(calcMode());
}

QString Backend::expression() const {
    return m_mode == Convert ? QString() : m_calculator.expression(calcMode());
}

QVariantList Backend::history() const {
    QVariantList list;
    const auto &entries = m_calculator.history();
    list.reserve(entries.size());
    for (const auto &entry : entries) {
        QVariantMap map;
        map.insert(QStringLiteral("expression"), entry.expression);
        map.insert(QStringLiteral("result"), entry.result);
        map.insert(QStringLiteral("text"), entry.expression + QStringLiteral(" = ") + entry.result);
        list << map;
    }
    return list;
}

void Backend::setMode(int mode) {
    if (mode < Standard || mode > Convert || mode == m_mode)
        return;
    m_mode = mode;
    persistIfChanged();
    emit changed();
}

void Backend::setCategory(int index) {
    if (!m_converter.setCategory(index))
        return;
    persistIfChanged();
    emit unitsChanged();
    emit changed();
}

void Backend::setFromUnit(int index) {
    if (!m_converter.setFrom(index))
        return;
    persistIfChanged();
    emit changed();
}

void Backend::setToUnit(int index) {
    if (!m_converter.setTo(index))
        return;
    persistIfChanged();
    emit changed();
}

void Backend::swapUnits() {
    m_converter.swap();
    persistIfChanged();
    emit changed();
}

void Backend::editSide(bool bottom) {
    if (m_mode != Convert || !m_converter.editSide(bottom))
        return;
    persistIfChanged();
    emit changed();
}

void Backend::toggleAngleUnit() {
    m_calculator.toggleAngleUnit();
    emit changed();
}

void Backend::clearHistory() {
    m_calculator.clearHistory();
    emit changed();
}

void Backend::press(const QString &key) {
    if (m_mode == Convert)
        m_converter.press(key);
    else
        m_calculator.press(calcMode(), key);
    emit changed();
}

void Backend::copy() {
    const bool hasError = m_mode == Convert ? m_converter.hasError() : m_calculator.hasError(calcMode());
    if (!hasError)
        QGuiApplication::clipboard()->setText(m_mode == Convert ? output() : display());
}

void Backend::paste() {
    bool ok = false;
    const double x = QGuiApplication::clipboard()->text().trimmed().replace(',', '.').toDouble(&ok);
    if (!ok || !std::isfinite(x))
        return;
    if (m_mode == Convert)
        m_converter.setValue(x);
    else
        m_calculator.setValue(calcMode(), x);
    emit changed();
}

void Backend::recall(int index) {
    if (m_mode == Convert || !m_calculator.recall(calcMode(), index))
        return;
    emit changed();
}
