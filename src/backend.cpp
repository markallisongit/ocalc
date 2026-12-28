#include "backend.h"
#include <QClipboard>
#include <QGuiApplication>
#include <QLocale>
#include <QSettings>
#include <cmath>

namespace {
struct Unit {
  const char *symbol;
  const char *name;
  double scale;
  double zero = 0;
};
const QVector<QVector<Unit>> groups = {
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
     {"nmi", QT_TR_NOOP("Nautical miles"), 1852}},
    {{"km/h", QT_TR_NOOP("Kilometres per hour"), 1 / 3.6},
     {"mph", QT_TR_NOOP("Miles per hour"), .44704},
     {"m/s", QT_TR_NOOP("Metres per second"), 1},
     {"ft/s", QT_TR_NOOP("Feet per second"), .3048},
     {"kn", QT_TR_NOOP("Knots"), 1852. / 3600}},
    {{"°C", QT_TR_NOOP("Celsius"), 1},
     {"°F", QT_TR_NOOP("Fahrenheit"), 5. / 9, 32},
     {"K", QT_TR_NOOP("Kelvin"), 1, 273.15}},
    {{"kg", QT_TR_NOOP("Kilograms"), 1},
     {"lb", QT_TR_NOOP("Pounds"), .45359237},
     {"g", QT_TR_NOOP("Grams"), .001},
     {"mg", QT_TR_NOOP("Milligrams"), 1e-6},
     {"oz", QT_TR_NOOP("Ounces"), .028349523125},
     {"st", QT_TR_NOOP("Stones"), 6.35029318},
     {"t", QT_TR_NOOP("Tonnes"), 1000}},
    {{"L", QT_TR_NOOP("Litres"), 1},
     {"US gal", QT_TR_NOOP("US gallons"), 3.785411784},
     {"UK gal", QT_TR_NOOP("Imperial gallons"), 4.54609},
     {"mL", QT_TR_NOOP("Millilitres"), .001},
     {"m³", QT_TR_NOOP("Cubic metres"), 1000},
     {"US fl oz", QT_TR_NOOP("US fluid ounces"), .0295735295625},
     {"US cup", QT_TR_NOOP("US cups"), .2365882365},
     {"US pt", QT_TR_NOOP("US pints"), .473176473}},
    {{"m²", QT_TR_NOOP("Square metres"), 1},
     {"ft²", QT_TR_NOOP("Square feet"), .09290304},
     {"km²", QT_TR_NOOP("Square kilometres"), 1e6},
     {"cm²", QT_TR_NOOP("Square centimetres"), .0001},
     {"ha", QT_TR_NOOP("Hectares"), 10000},
     {"acre", QT_TR_NOOP("Acres"), 4046.8564224},
     {"mi²", QT_TR_NOOP("Square miles"), 2589988.110336},
     {"in²", QT_TR_NOOP("Square inches"), .00064516}},
    {{"h", QT_TR_NOOP("Hours"), 3600},
     {"min", QT_TR_NOOP("Minutes"), 60},
     {"s", QT_TR_NOOP("Seconds"), 1},
     {"ms", QT_TR_NOOP("Milliseconds"), .001},
     {"d", QT_TR_NOOP("Days"), 86400},
     {"wk", QT_TR_NOOP("Weeks"), 604800}},
    {{"GB", QT_TR_NOOP("Gigabytes"), 1e9},
     {"GiB", QT_TR_NOOP("Gibibytes"), 1073741824},
     {"bit", QT_TR_NOOP("Bits"), .125},
     {"B", QT_TR_NOOP("Bytes"), 1},
     {"kB", QT_TR_NOOP("Kilobytes"), 1000},
     {"KiB", QT_TR_NOOP("Kibibytes"), 1024},
     {"MB", QT_TR_NOOP("Megabytes"), 1e6},
     {"MiB", QT_TR_NOOP("Mebibytes"), 1048576},
     {"TB", QT_TR_NOOP("Terabytes"), 1e12},
     {"TiB", QT_TR_NOOP("Tebibytes"), 1099511627776}},
    {{"kJ", QT_TR_NOOP("Kilojoules"), 1000},
     {"kcal", QT_TR_NOOP("Kilocalories"), 4184},
     {"J", QT_TR_NOOP("Joules"), 1},
     {"Wh", QT_TR_NOOP("Watt-hours"), 3600},
     {"kWh", QT_TR_NOOP("Kilowatt-hours"), 3600000}},
    {{"bar", QT_TR_NOOP("Bar"), 1e5},
     {"psi", QT_TR_NOOP("Pounds per square inch"), 6894.757293168},
     {"Pa", QT_TR_NOOP("Pascals"), 1},
     {"kPa", QT_TR_NOOP("Kilopascals"), 1000},
     {"atm", QT_TR_NOOP("Atmospheres"), 101325},
     {"Torr", QT_TR_NOOP("Torr"), 101325. / 760}},
    {{"°", QT_TR_NOOP("Degrees"), M_PI / 180},
     {"rad", QT_TR_NOOP("Radians"), 1},
     {"grad", QT_TR_NOOP("Gradians"), M_PI / 200},
     {"turn", QT_TR_NOOP("Turns"), 2 * M_PI}},
    {{"kW", QT_TR_NOOP("Kilowatts"), 1000},
     {"hp", QT_TR_NOOP("Horsepower"), 745.699871582},
     {"W", QT_TR_NOOP("Watts"), 1},
     {"MW", QT_TR_NOOP("Megawatts"), 1e6}}};
QString fmt(double x, int precision = 14) {
  return QString::number(x, 'g', precision);
}
int priority(QString op) {
  if (op == "^")
    return 3;
  if (op == "×" || op == "÷" || op == "mod")
    return 2;
  return op == "+" || op == "−" ? 1 : 0;
}
double apply(double a, QString op, double b) {
  if (op == "+")
    return a + b;
  if (op == "−")
    return a - b;
  if (op == "×")
    return a * b;
  if (op == "÷")
    return a / b;
  if (op == "mod")
    return std::fmod(a, b);
  return std::pow(a, b);
}
} // namespace
Backend::Backend(const QString &settingsPath, QObject *parent)
    : QObject(parent), m_settingsPath(settingsPath) {
  if (!m_settingsPath.isEmpty()) {
    QSettings settings(m_settingsPath, QSettings::IniFormat);
    bool ok = false;
    const int savedMode = settings.value("mode", 0).toInt(&ok);
    if (ok && savedMode >= 0 && savedMode < 3)
      mode = savedMode;
    const int savedCategory = settings.value("category", 0).toInt(&ok);
    if (ok && savedCategory >= 0 && savedCategory < groups.size())
      category = savedCategory;
    const int unitCount = groups[category].size();
    const int savedFrom = settings.value("from", 0).toInt(&ok);
    if (ok && savedFrom >= 0 && savedFrom < unitCount)
      from = savedFrom;
    const int savedTo = settings.value("to", 1).toInt(&ok);
    if (ok && savedTo >= 0 && savedTo < unitCount)
      to = savedTo;
    if (from == to)
      to = from == 0 ? 1 : 0;
    reverse = settings.value("reverse", false).toBool();
  }
}
void Backend::saveState() const {
  if (m_settingsPath.isEmpty())
    return;
  QSettings settings(m_settingsPath, QSettings::IniFormat);
  settings.setValue("mode", mode);
  settings.setValue("category", category);
  settings.setValue("from", from);
  settings.setValue("to", to);
  settings.setValue("reverse", reverse);
}
QStringList Backend::units() const {
  QStringList list;
  for (auto u : groups[category])
    list << QString::fromUtf8(u.symbol);
  return list;
}
QStringList Backend::names() const {
  QStringList list;
  for (const auto &unit : groups[category])
    list << QCoreApplication::translate("Backend", unit.name);
  return list;
}
void Backend::editSide(bool bottom) {
  if (mode != 2 || bottom == reverse)
    return;
  const double value = converted();
  if (!std::isfinite(value))
    return;
  reverse = bottom;
  enter(value);
  saveState();
  emit changed();
}
double Backend::converted() const {
  auto a = groups[category][reverse ? to : from],
       b = groups[category][reverse ? from : to];
  double x = states[2].entry.toDouble();
  if (from == to)
    return x;
  double y = (x - a.zero) * a.scale / b.scale + b.zero;
  if (category == 2 && std::abs(y) < 1e-12)
    y = 0;
  return y;
}
QString Backend::output() const {
  const double y = converted();
  return std::isfinite(y) ? fmt(y, 10) : tr("Overflow");
}
QString Backend::display() const {
  auto &s = states[mode];
  return s.error    ? tr("Math error")
         : s.typing ? s.entry
                    : fmt(s.entry.toDouble());
}
QString Backend::expression() const {
  auto &s = states[mode];
  QString text;
  for (auto step : s.pending)
    text +=
        step.op == "(" ? QString("(") : fmt(step.left) + " " + step.op + " ";
  return text + s.caption;
}
void Backend::select(int field, int index) {
  bool stateChanged = false;
  if (field == 0 && index >= 0 && index < 3) {
    mode = index;
    stateChanged = true;
  }
  if (field == 1 && index != category && index >= 0 && index < groups.size()) {
    category = index;
    reverse = false;
    from = 0;
    to = 1;
    stateChanged = true;
    emit unitsChanged();
  }
  if (index >= 0 && index < groups[category].size()) {
    if ((field == 2 && index == to) || (field == 3 && index == from)) {
      std::swap(from, to);
      stateChanged = true;
    } else if (field == 2) {
      from = index;
      stateChanged = true;
    } else if (field == 3) {
      to = index;
      stateChanged = true;
    }
  }
  if (stateChanged)
    saveState();
  emit changed();
}
void Backend::enter(double x) {
  auto &s = states[mode];
  if (!std::isfinite(x)) {
    s.error = true;
    return;
  }
  s.entry = fmt(x, 17);
  s.waiting = s.typing = false;
}
void Backend::copy() {
  if (!states[mode].error)
    QGuiApplication::clipboard()->setText(mode == 2 ? output() : display());
}
void Backend::paste() {
  bool ok;
  double x =
      QGuiApplication::clipboard()->text().trimmed().replace(',', '.').toDouble(
          &ok);
  if (ok && std::isfinite(x)) {
    auto &s = states[mode];
    if (s.error)
      s = {};
    s.caption.clear();
    s.repeat = {};
    enter(x);
    emit changed();
  }
}
void Backend::recall(int i) {
  if (i < 0 || i >= results.size() || mode == 2)
    return;
  auto &s = states[mode];
  if (s.error)
    s = {};
  s.caption.clear();
  s.repeat = {};
  enter(results[i].toDouble());
  emit changed();
}
void Backend::press(QString key) {
  process(key);
  emit changed();
}
void Backend::process(QString k) {
  auto &s = states[mode];
  if (k == "clearHistory") {
    history.clear();
    results.clear();
    return;
  }
  if (k == "00" && mode == 2) {
    process("0");
    process("0");
    return;
  }
  if (k == "swap") {
    std::swap(from, to);
    saveState();
    return;
  }
  if (k == "DEG" || k == "RAD") {
    degrees = !degrees;
    return;
  }
  if (k == "C") {
    s = {};
    return;
  }
  bool digit = k.size() == 1 && (k[0].isDigit() || k == ".");
  if (s.error) {
    if (!digit && k != "CE" && k != "⌫")
      return;
    s = {};
  }
  if (k == "CE") {
    s.entry = "0";
    s.typing = s.waiting = false;
    s.caption.clear();
    s.repeat = {};
    return;
  }
  if (k == "⌫") {
    if (s.typing) {
      s.entry.chop(1);
      if (s.entry.isEmpty() || s.entry == "-")
        s.entry = "0";
    }
    return;
  }
  if (digit) {
    s.caption.clear();
    s.repeat = {};
    if (!s.typing)
      s.entry = "0";
    s.typing = true;
    s.waiting = false;
    if (k == "." && s.entry.contains('.'))
      return;
    if (k != "." && (s.entry == "0" || s.entry == "-0"))
      s.entry.chop(1);
    if (s.entry.size() < 16)
      s.entry += k;
    return;
  }
  if (k == "±") {
    if (s.typing || s.waiting || s.entry == "0") {
      if (s.waiting)
        s.entry = "0";
      s.typing = true;
      s.waiting = false;
      s.entry = s.entry.startsWith('-') ? s.entry.mid(1) : "-" + s.entry;
    } else
      enter(-s.entry.toDouble());
    s.caption.clear();
    s.repeat = {};
    return;
  }
  if (mode == 2)
    return;
  double x = s.entry.toDouble();
  if (k == "MC") {
    stored = false;
    memory = 0;
    return;
  }
  if (k == "MR") {
    if (stored) {
      s.caption.clear();
      s.repeat = {};
      enter(memory);
    }
    return;
  }
  if (k == "MS" || k == "M+" || k == "M−") {
    double v = k == "MS" ? x : memory + (k == "M+" ? x : -x);
    if (!std::isfinite(v)) {
      s.error = true;
      return;
    }
    memory = v;
    stored = true;
    s.typing = false;
    return;
  }
  if (k == "−" && !s.typing && !s.waiting && s.entry == "0" &&
      s.caption.isEmpty()) {
    process("±");
    return;
  }
  if (k == "(") {
    if (s.pending.size() >= 100 ||
        (!s.waiting && (s.typing || !s.pending.empty())))
      return;
    s.pending.append(Step{0, "("});
    s.caption.clear();
    s.repeat = {};
    s.waiting = true;
    s.entry = "0";
    return;
  }
  if (priority(k) || k == "=" || k == ")") {
    if (k == ")" &&
        (s.waiting || std::none_of(s.pending.begin(), s.pending.end(),
                                   [](auto a) { return a.op == "("; })))
      return;
    if (s.waiting && priority(k)) {
      if (s.pending.last().op == "(") {
        if (k == "−")
          process("±");
        return;
      }
      s.pending.removeLast();
    }
    QString line = expression() + (s.caption.isEmpty() ? display() : QString());
    if (k == "=" && s.pending.isEmpty()) {
      if (s.repeat.op.isEmpty())
        return;
      line = display() + " " + s.repeat.op + " " + fmt(s.repeat.left);
      x = apply(x, s.repeat.op, s.repeat.left);
    }
    while (!s.pending.empty()) {
      auto a = s.pending.last();
      if (a.op == "(") {
        if (priority(k))
          break;
        s.pending.removeLast();
        if (k == ")")
          break;
        continue;
      }
      if (mode == 1 &&
          (priority(a.op) < priority(k) || (a.op == "^" && k == "^")))
        break;
      s.pending.removeLast();
      if (k == "=")
        s.repeat = {x, a.op};
      x = apply(a.left, a.op, x);
      if (!std::isfinite(x)) {
        s.error = true;
        return;
      }
    }
    enter(x);
    if (s.error)
      return;
    s.caption.clear();
    if (k == "=") {
      s.caption = line + " =";
      history.prepend(s.caption + " " + display());
      results.prepend(s.entry);
      if (history.size() > 50) {
        history.removeLast();
        results.removeLast();
      }
    } else if (priority(k)) {
      if (s.pending.size() >= 100) {
        s.error = true;
        return;
      }
      s.pending.append(Step{mode == 0 ? fmt(x, 16).toDouble() : x, k});
      s.waiting = true;
      s.repeat = {};
    }
    return;
  }
  double angle = degrees ? M_PI / 180 : 1;
  double y = x;
  const double radians = (degrees ? std::remainder(x, 360) : x) * angle;
  if (k == "π")
    y = M_PI;
  else if (k == "e")
    y = M_E;
  else if (k == "√")
    y = std::sqrt(x);
  else if (k == "x²")
    y = x * x;
  else if (k == "1/x")
    y = 1 / x;
  else if (k == "%") {
    y = x / 100;
    if (!s.pending.empty() && priority(s.pending.last().op) == 1)
      y *= s.pending.last().left;
  } else if (k == "sin")
    y = std::sin(radians);
  else if (k == "cos")
    y = std::cos(radians);
  else if (k == "tan")
    y = std::abs(std::cos(radians)) < 1e-15 ? NAN : std::tan(radians);
  else if (k == "asin")
    y = std::asin(x) / angle;
  else if (k == "acos")
    y = std::acos(x) / angle;
  else if (k == "atan")
    y = std::atan(x) / angle;
  else if (k == "ln")
    y = std::log(x);
  else if (k == "log")
    y = std::log10(x);
  else if (k == "10ˣ")
    y = std::pow(10, x);
  else if (k == "eˣ")
    y = std::exp(x);
  else if (k == "n!")
    y = x >= 0 && x <= 170 && x == std::floor(x) ? std::tgamma(x + 1) : NAN;
  else if (k == "|x|")
    y = std::abs(x);
  else
    return;
  if (degrees && ((k == "sin" && std::remainder(x, 180) == 0) ||
                  (k == "cos" && std::abs(std::remainder(x, 180)) == 90) ||
                  (k == "tan" && std::remainder(x, 180) == 0)))
    y = 0;
  s.caption = k == "π" || k == "e" ? k : k + "(" + display() + ")";
  s.repeat = {};
  enter(y);
}
