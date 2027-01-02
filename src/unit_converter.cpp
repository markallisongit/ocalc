#include "unit_converter.h"

#include <QCoreApplication>
#include <QVector>
#include <algorithm>
#include <cmath>

namespace {

struct Unit {
    const char *symbol;
    const char *name;
    double scale;
    double zero = 0;
};

struct Category {
    const char *name;
    bool clampNearZero;
    QVector<Unit> units;
};

const QVector<Category> &catalog() {
    static const QVector<Category> categories = {
        {QT_TR_NOOP("Length"), false,
         {{"km", QT_TR_NOOP("Kilometres"), 1000},
          {"mi", QT_TR_NOOP("Miles"), 1609.344},
          {"m", QT_TR_NOOP("Metres"), 1},
          {"cm", QT_TR_NOOP("Centimetres"), .01},
          {"mm", QT_TR_NOOP("Millimetres"), .001},
          {"µm", QT_TR_NOOP("Micrometres"), 1e-6},
          {"nm", QT_TR_NOOP("Nanometres"), 1e-9},
          {"in", QT_TR_NOOP("Inches"), .0254},
          {"ft", QT_TR_NOOP("Feet"), .3048},
          {"yd", QT_TR_NOOP("Yards"), .9144},
          {"nmi", QT_TR_NOOP("Nautical miles"), 1852}}},
        {QT_TR_NOOP("Speed"), false,
         {{"km/h", QT_TR_NOOP("Kilometres per hour"), 1 / 3.6},
          {"mph", QT_TR_NOOP("Miles per hour"), .44704},
          {"m/s", QT_TR_NOOP("Metres per second"), 1},
          {"ft/s", QT_TR_NOOP("Feet per second"), .3048},
          {"kn", QT_TR_NOOP("Knots"), 1852. / 3600}}},
        {QT_TR_NOOP("Temperature"), true,
         {{"°C", QT_TR_NOOP("Celsius"), 1},
          {"°F", QT_TR_NOOP("Fahrenheit"), 5. / 9, 32},
          {"K", QT_TR_NOOP("Kelvin"), 1, 273.15}}},
        {QT_TR_NOOP("Mass"), false,
         {{"kg", QT_TR_NOOP("Kilograms"), 1},
          {"lb", QT_TR_NOOP("Pounds"), .45359237},
          {"g", QT_TR_NOOP("Grams"), .001},
          {"mg", QT_TR_NOOP("Milligrams"), 1e-6},
          {"oz", QT_TR_NOOP("Ounces"), .028349523125},
          {"st", QT_TR_NOOP("Stones"), 6.35029318},
          {"t", QT_TR_NOOP("Tonnes"), 1000}}},
        {QT_TR_NOOP("Volume"), false,
         {{"L", QT_TR_NOOP("Litres"), 1},
          {"US gal", QT_TR_NOOP("US gallons"), 3.785411784},
          {"UK gal", QT_TR_NOOP("Imperial gallons"), 4.54609},
          {"mL", QT_TR_NOOP("Millilitres"), .001},
          {"m³", QT_TR_NOOP("Cubic metres"), 1000},
          {"US fl oz", QT_TR_NOOP("US fluid ounces"), .0295735295625},
          {"US cup", QT_TR_NOOP("US cups"), .2365882365},
          {"US pt", QT_TR_NOOP("US pints"), .473176473}}},
        {QT_TR_NOOP("Area"), false,
         {{"m²", QT_TR_NOOP("Square metres"), 1},
          {"ft²", QT_TR_NOOP("Square feet"), .09290304},
          {"km²", QT_TR_NOOP("Square kilometres"), 1e6},
          {"cm²", QT_TR_NOOP("Square centimetres"), .0001},
          {"ha", QT_TR_NOOP("Hectares"), 10000},
          {"acre", QT_TR_NOOP("Acres"), 4046.8564224},
          {"mi²", QT_TR_NOOP("Square miles"), 2589988.110336},
          {"in²", QT_TR_NOOP("Square inches"), .00064516}}},
        {QT_TR_NOOP("Time"), false,
         {{"h", QT_TR_NOOP("Hours"), 3600},
          {"min", QT_TR_NOOP("Minutes"), 60},
          {"s", QT_TR_NOOP("Seconds"), 1},
          {"ms", QT_TR_NOOP("Milliseconds"), .001},
          {"d", QT_TR_NOOP("Days"), 86400},
          {"wk", QT_TR_NOOP("Weeks"), 604800}}},
        {QT_TR_NOOP("Data"), false,
         {{"GB", QT_TR_NOOP("Gigabytes"), 1e9},
          {"GiB", QT_TR_NOOP("Gibibytes"), 1073741824},
          {"bit", QT_TR_NOOP("Bits"), .125},
          {"B", QT_TR_NOOP("Bytes"), 1},
          {"kB", QT_TR_NOOP("Kilobytes"), 1000},
          {"KiB", QT_TR_NOOP("Kibibytes"), 1024},
          {"MB", QT_TR_NOOP("Megabytes"), 1e6},
          {"MiB", QT_TR_NOOP("Mebibytes"), 1048576},
          {"TB", QT_TR_NOOP("Terabytes"), 1e12},
          {"TiB", QT_TR_NOOP("Tebibytes"), 1099511627776}}},
        {QT_TR_NOOP("Energy"), false,
         {{"kJ", QT_TR_NOOP("Kilojoules"), 1000},
          {"kcal", QT_TR_NOOP("Kilocalories"), 4184},
          {"J", QT_TR_NOOP("Joules"), 1},
          {"Wh", QT_TR_NOOP("Watt-hours"), 3600},
          {"kWh", QT_TR_NOOP("Kilowatt-hours"), 3600000}}},
        {QT_TR_NOOP("Pressure"), false,
         {{"bar", QT_TR_NOOP("Bar"), 1e5},
          {"psi", QT_TR_NOOP("Pounds per square inch"), 6894.757293168},
          {"Pa", QT_TR_NOOP("Pascals"), 1},
          {"kPa", QT_TR_NOOP("Kilopascals"), 1000},
          {"atm", QT_TR_NOOP("Atmospheres"), 101325},
          {"Torr", QT_TR_NOOP("Torr"), 101325. / 760}}},
        {QT_TR_NOOP("Angle"), false,
         {{"°", QT_TR_NOOP("Degrees"), M_PI / 180},
          {"rad", QT_TR_NOOP("Radians"), 1},
          {"grad", QT_TR_NOOP("Gradians"), M_PI / 200},
          {"turn", QT_TR_NOOP("Turns"), 2 * M_PI}}},
        {QT_TR_NOOP("Power"), false,
         {{"kW", QT_TR_NOOP("Kilowatts"), 1000},
          {"hp", QT_TR_NOOP("Horsepower"), 745.699871582},
          {"W", QT_TR_NOOP("Watts"), 1},
          {"MW", QT_TR_NOOP("Megawatts"), 1e6}}}};
    return categories;
}

QString formatNumber(double value, int precision = 14) {
    return QString::number(value, 'g', precision);
}

} // namespace

int UnitConverter::categoryCount() {
    return static_cast<int>(catalog().size());
}

QStringList UnitConverter::categoryNames() {
    QStringList list;
    list.reserve(catalog().size());
    for (const auto &cat : catalog())
        list << QCoreApplication::translate("UnitConverter", cat.name);
    return list;
}

QStringList UnitConverter::unitSymbols() const {
    QStringList list;
    for (const auto &u : catalog()[m_category].units)
        list << QString::fromUtf8(u.symbol);
    return list;
}

QStringList UnitConverter::unitNames() const {
    QStringList list;
    for (const auto &u : catalog()[m_category].units)
        list << QCoreApplication::translate("UnitConverter", u.name);
    return list;
}

QString UnitConverter::display() const {
    if (m_error)
        return QCoreApplication::translate("UnitConverter", QT_TR_NOOP("Math error"));
    return m_typing ? m_entry : formatNumber(m_entry.toDouble());
}

QString UnitConverter::output() const {
    const double y = converted();
    return std::isfinite(y) ? formatNumber(y, 10)
                            : QCoreApplication::translate("UnitConverter", QT_TR_NOOP("Overflow"));
}

void UnitConverter::applyState(const State &state) {
    m_category = (state.category >= 0 && state.category < catalog().size()) ? state.category : 0;
    const int unitCount = static_cast<int>(catalog()[m_category].units.size());
    m_from = (state.from >= 0 && state.from < unitCount) ? state.from : 0;
    m_to = (state.to >= 0 && state.to < unitCount) ? state.to : 1;
    if (m_from == m_to)
        m_to = m_from == 0 ? 1 : 0;
    m_reverse = state.reverse;
}

bool UnitConverter::setCategory(int index) {
    if (index == m_category || index < 0 || index >= catalog().size())
        return false;
    m_category = index;
    m_reverse = false;
    m_from = 0;
    m_to = 1;
    return true;
}

bool UnitConverter::setFrom(int index) {
    const int unitCount = static_cast<int>(catalog()[m_category].units.size());
    if (index < 0 || index >= unitCount || index == m_from)
        return false;
    if (index == m_to) {
        std::swap(m_from, m_to);
        return true;
    }
    m_from = index;
    return true;
}

bool UnitConverter::setTo(int index) {
    const int unitCount = static_cast<int>(catalog()[m_category].units.size());
    if (index < 0 || index >= unitCount || index == m_to)
        return false;
    if (index == m_from) {
        std::swap(m_from, m_to);
        return true;
    }
    m_to = index;
    return true;
}

bool UnitConverter::swap() {
    std::swap(m_from, m_to);
    return true;
}

bool UnitConverter::editSide(bool bottom) {
    if (bottom == m_reverse)
        return false;
    const double value = converted();
    if (!std::isfinite(value))
        return false;
    m_reverse = bottom;
    enter(value);
    return true;
}

void UnitConverter::press(const QString &key) {
    if (key == QLatin1String("00")) {
        press(QStringLiteral("0"));
        press(QStringLiteral("0"));
        return;
    }
    if (key == QLatin1String("C")) {
        m_entry = QStringLiteral("0");
        m_typing = false;
        m_error = false;
        return;
    }
    const bool digit = key.size() == 1 && (key[0].isDigit() || key == QLatin1String("."));
    if (m_error) {
        if (!digit && key != QLatin1String("CE") && key != QStringLiteral("⌫"))
            return;
        m_entry = QStringLiteral("0");
        m_typing = false;
        m_error = false;
    }
    if (key == QLatin1String("CE")) {
        m_entry = QStringLiteral("0");
        m_typing = false;
        return;
    }
    if (key == QStringLiteral("⌫")) {
        if (m_typing) {
            m_entry.chop(1);
            if (m_entry.isEmpty() || m_entry == QLatin1String("-"))
                m_entry = QStringLiteral("0");
        }
        return;
    }
    if (digit) {
        if (!m_typing)
            m_entry = QStringLiteral("0");
        m_typing = true;
        if (key == QLatin1String(".") && m_entry.contains('.'))
            return;
        if (key != QLatin1String(".") && (m_entry == QLatin1String("0") || m_entry == QLatin1String("-0")))
            m_entry.chop(1);
        if (m_entry.size() < 16)
            m_entry += key;
        return;
    }
    if (key == QStringLiteral("±") || key == QStringLiteral("−")) {
        if (m_typing || m_entry == QLatin1String("0")) {
            m_typing = true;
            m_entry = m_entry.startsWith('-') ? m_entry.mid(1) : QLatin1Char('-') + m_entry;
        } else {
            enter(-m_entry.toDouble());
        }
    }
}

void UnitConverter::setValue(double value) {
    if (!std::isfinite(value))
        return;
    m_error = false;
    enter(value);
}

double UnitConverter::converted() const {
    const auto &cat = catalog()[m_category];
    const auto &a = cat.units[m_reverse ? m_to : m_from];
    const auto &b = cat.units[m_reverse ? m_from : m_to];
    const double x = m_entry.toDouble();
    if (m_from == m_to)
        return x;
    double y = (x - a.zero) * a.scale / b.scale + b.zero;
    if (cat.clampNearZero && std::abs(y) < 1e-12)
        y = 0;
    return y;
}

void UnitConverter::enter(double value) {
    if (!std::isfinite(value)) {
        m_error = true;
        return;
    }
    m_entry = formatNumber(value, 17);
    m_typing = false;
}
