#include "backend.h"
#include <QClipboard>
#include <QGuiApplication>
#include <QLocale>
#include <cmath>

namespace {
struct Unit {
  const char *symbol;
  double scale;
  double zero = 0;
};
const QVector<QVector<Unit>> groups = {
    {{"km", 1000},
     {"mi", 1609.344},
     {"m", 1},
     {"cm", .01},
     {"mm", .001},
     {"µm", 1e-6},
     {"nm", 1e-9},
     {"in", .0254},
     {"ft", .3048},
     {"yd", .9144},
     {"nmi", 1852}},
    {{"km/h", 1 / 3.6},
     {"mph", .44704},
     {"m/s", 1},
     {"ft/s", .3048},
     {"kn", 1852. / 3600}},
    {{"°C", 1}, {"°F", 5. / 9, 32}, {"K", 1, 273.15}},
    {{"kg", 1},
     {"lb", .45359237},
     {"g", .001},
     {"mg", 1e-6},
     {"oz", .028349523125},
     {"st", 6.35029318},
     {"t", 1000}},
    {{"L", 1},
     {"US gal", 3.785411784},
     {"UK gal", 4.54609},
     {"mL", .001},
     {"m³", 1000},
     {"US fl oz", .0295735295625},
     {"US cup", .2365882365},
     {"US pt", .473176473}},
    {{"m²", 1},
     {"ft²", .09290304},
     {"km²", 1e6},
     {"cm²", .0001},
     {"ha", 10000},
     {"acre", 4046.8564224},
     {"mi²", 2589988.110336},
     {"in²", .00064516}},
    {{"h", 3600},
     {"min", 60},
     {"s", 1},
     {"ms", .001},
     {"d", 86400},
     {"wk", 604800}},
    {{"GB", 1e9},
     {"GiB", 1073741824},
     {"bit", .125},
     {"B", 1},
     {"kB", 1000},
     {"KiB", 1024},
     {"MB", 1e6},
     {"MiB", 1048576},
     {"TB", 1e12},
     {"TiB", 1099511627776}},
    {{"kJ", 1000}, {"kcal", 4184}, {"J", 1}, {"Wh", 3600}, {"kWh", 3600000}},
    {{"bar", 1e5},
     {"psi", 6894.757293168},
     {"Pa", 1},
     {"kPa", 1000},
     {"atm", 101325},
     {"Torr", 101325. / 760}},
    {{"°", M_PI / 180}, {"rad", 1}, {"grad", M_PI / 200}, {"turn", 2 * M_PI}},
    {{"kW", 1000}, {"hp", 745.699871582}, {"W", 1}, {"MW", 1e6}}};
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
QStringList Backend::units() const {
  QStringList list;
  for (auto u : groups[category])
    list << QString::fromUtf8(u.symbol);
  return list;
}
QString Backend::output() const {
  auto a = groups[category][from], b = groups[category][to];
  double x = states[2].entry.toDouble();
  if (from == to)
    return fmt(x);
  double y = (x - a.zero) * a.scale / b.scale + b.zero;
  if (category == 2 && std::abs(y) < 1e-12)
    y = 0;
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
  if (field == 0 && index >= 0 && index < 3)
    mode = index;
  if (field == 1 && index >= 0 && index < groups.size()) {
    category = index;
    from = 0;
    to = 1;
  }
  if (index >= 0 && index < groups[category].size()) {
    if (field == 2)
      from = index;
    if (field == 3)
      to = index;
  }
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
  if (k == "swap") {
    std::swap(from, to);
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
