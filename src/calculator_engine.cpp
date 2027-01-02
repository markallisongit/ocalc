#include "calculator_engine.h"

#include <QCoreApplication>
#include <algorithm>
#include <cmath>

namespace {

QString formatNumber(double value, int precision = 14) {
    return QString::number(value, 'g', precision);
}

int priority(const QString &op) {
    if (op == QLatin1String("^"))
        return 3;
    if (op == QStringLiteral("×") || op == QStringLiteral("÷") || op == QLatin1String("mod"))
        return 2;
    return op == QLatin1String("+") || op == QStringLiteral("−") ? 1 : 0;
}

double applyOp(double a, const QString &op, double b) {
    if (op == QLatin1String("+"))
        return a + b;
    if (op == QStringLiteral("−"))
        return a - b;
    if (op == QStringLiteral("×"))
        return a * b;
    if (op == QStringLiteral("÷"))
        return a / b;
    if (op == QLatin1String("mod"))
        return std::fmod(a, b);
    return std::pow(a, b);
}

} // namespace

QString CalculatorEngine::display(Mode mode) const {
    const auto &s = m_states[mode];
    if (s.error)
        return QCoreApplication::translate("CalculatorEngine", QT_TR_NOOP("Math error"));
    return s.typing ? s.entry : formatNumber(s.entry.toDouble());
}

QString CalculatorEngine::expression(Mode mode) const {
    const auto &s = m_states[mode];
    QString text;
    for (const auto &step : s.pending)
        text += step.op == QLatin1String("(") ? QStringLiteral("(") : formatNumber(step.left) + QLatin1Char(' ') + step.op + QLatin1Char(' ');
    return text + s.caption;
}

void CalculatorEngine::toggleAngleUnit() {
    m_degrees = !m_degrees;
}

void CalculatorEngine::clearHistory() {
    m_history.clear();
}

bool CalculatorEngine::recall(Mode mode, int index) {
    if (index < 0 || index >= m_history.size())
        return false;
    auto &s = m_states[mode];
    if (s.error)
        s = {};
    s.caption.clear();
    s.repeat = {};
    enter(s, m_history[index].rawValue.toDouble());
    return true;
}

void CalculatorEngine::setValue(Mode mode, double value) {
    if (!std::isfinite(value))
        return;
    auto &s = m_states[mode];
    if (s.error)
        s = {};
    s.caption.clear();
    s.repeat = {};
    enter(s, value);
}

void CalculatorEngine::enter(State &state, double value) {
    if (!std::isfinite(value)) {
        state.error = true;
        return;
    }
    state.entry = formatNumber(value, 17);
    state.waiting = state.typing = false;
}

void CalculatorEngine::press(Mode mode, const QString &k) {
    if (mode == Standard && (k == QLatin1String("^") || k == QLatin1String("(") || k == QLatin1String(")")))
        return;

    auto &s = m_states[mode];
    if (k == QLatin1String("DEG") || k == QLatin1String("RAD")) {
        toggleAngleUnit();
        return;
    }
    if (k == QLatin1String("C")) {
        s = {};
        return;
    }
    const bool digit = k.size() == 1 && (k[0].isDigit() || k == QLatin1String("."));
    if (s.error) {
        if (!digit && k != QLatin1String("CE") && k != QStringLiteral("⌫"))
            return;
        s = {};
    }
    if (k == QLatin1String("CE")) {
        s.entry = QStringLiteral("0");
        s.typing = s.waiting = false;
        s.caption.clear();
        s.repeat = {};
        return;
    }
    if (k == QStringLiteral("⌫")) {
        if (s.typing) {
            s.entry.chop(1);
            if (s.entry.isEmpty() || s.entry == QLatin1String("-"))
                s.entry = QStringLiteral("0");
        }
        return;
    }
    if (digit) {
        s.caption.clear();
        s.repeat = {};
        if (!s.typing)
            s.entry = QStringLiteral("0");
        s.typing = true;
        s.waiting = false;
        if (k == QLatin1String(".") && s.entry.contains('.'))
            return;
        if (k != QLatin1String(".") && (s.entry == QLatin1String("0") || s.entry == QLatin1String("-0")))
            s.entry.chop(1);
        if (s.entry.size() < 16)
            s.entry += k;
        return;
    }
    if (k == QStringLiteral("±")) {
        if (s.typing || s.waiting || s.entry == QLatin1String("0")) {
            if (s.waiting)
                s.entry = QStringLiteral("0");
            s.typing = true;
            s.waiting = false;
            s.entry = s.entry.startsWith('-') ? s.entry.mid(1) : QLatin1Char('-') + s.entry;
        } else {
            enter(s, -s.entry.toDouble());
        }
        s.caption.clear();
        s.repeat = {};
        return;
    }

    double x = s.entry.toDouble();
    if (k == QLatin1String("MC")) {
        m_stored = false;
        m_memory = 0;
        return;
    }
    if (k == QLatin1String("MR")) {
        if (m_stored) {
            s.caption.clear();
            s.repeat = {};
            enter(s, m_memory);
        }
        return;
    }
    if (k == QLatin1String("MS") || k == QLatin1String("M+") || k == QStringLiteral("M−")) {
        const double v = k == QLatin1String("MS") ? x : m_memory + (k == QLatin1String("M+") ? x : -x);
        if (!std::isfinite(v)) {
            s.error = true;
            return;
        }
        m_memory = v;
        m_stored = true;
        s.typing = false;
        return;
    }
    if (k == QStringLiteral("−") && !s.typing && !s.waiting && s.entry == QLatin1String("0") && s.caption.isEmpty()) {
        press(mode, QStringLiteral("±"));
        return;
    }
    if (k == QLatin1String("(")) {
        if (s.pending.size() >= 100 || (!s.waiting && (s.typing || !s.pending.empty())))
            return;
        s.pending.append(Step{0, QStringLiteral("(")});
        s.caption.clear();
        s.repeat = {};
        s.waiting = true;
        s.entry = QStringLiteral("0");
        return;
    }
    if (priority(k) || k == QLatin1String("=") || k == QLatin1String(")")) {
        if (k == QLatin1String(")")
            && (s.waiting
                || std::none_of(s.pending.begin(), s.pending.end(),
                                [](const Step &a) { return a.op == QLatin1String("("); })))
            return;
        if (s.waiting && priority(k)) {
            if (s.pending.last().op == QLatin1String("(")) {
                if (k == QStringLiteral("−"))
                    press(mode, QStringLiteral("±"));
                return;
            }
            s.pending.removeLast();
        }
        QString line = expression(mode) + (s.caption.isEmpty() ? display(mode) : QString());
        if (k == QLatin1String("=") && s.pending.isEmpty()) {
            if (s.repeat.op.isEmpty())
                return;
            line = display(mode) + QLatin1Char(' ') + s.repeat.op + QLatin1Char(' ') + formatNumber(s.repeat.left);
            x = applyOp(x, s.repeat.op, s.repeat.left);
        }
        while (!s.pending.empty()) {
            const auto a = s.pending.last();
            if (a.op == QLatin1String("(")) {
                if (priority(k))
                    break;
                s.pending.removeLast();
                if (k == QLatin1String(")"))
                    break;
                continue;
            }
            if (mode == Scientific && (priority(a.op) < priority(k) || (a.op == QLatin1String("^") && k == QLatin1String("^"))))
                break;
            s.pending.removeLast();
            if (k == QLatin1String("="))
                s.repeat = {x, a.op};
            x = applyOp(a.left, a.op, x);
            if (!std::isfinite(x)) {
                s.error = true;
                return;
            }
        }
        enter(s, x);
        if (s.error)
            return;
        s.caption.clear();
        if (k == QLatin1String("=")) {
            const QString res = display(mode);
            s.caption = line + QStringLiteral(" =");
            m_history.prepend(HistoryEntry{line, res, s.entry});
            if (m_history.size() > 50)
                m_history.removeLast();
        } else if (priority(k)) {
            if (s.pending.size() >= 100) {
                s.error = true;
                return;
            }
            s.pending.append(Step{mode == Standard ? formatNumber(x, 16).toDouble() : x, k});
            s.waiting = true;
            s.repeat = {};
        }
        return;
    }

    const double angle = m_degrees ? M_PI / 180 : 1;
    double y = x;
    const double radians = (m_degrees ? std::remainder(x, 360) : x) * angle;
    if (k == QStringLiteral("π"))
        y = M_PI;
    else if (k == QLatin1String("e"))
        y = M_E;
    else if (k == QStringLiteral("√"))
        y = std::sqrt(x);
    else if (k == QStringLiteral("x²"))
        y = x * x;
    else if (k == QLatin1String("1/x"))
        y = 1 / x;
    else if (k == QLatin1String("%")) {
        y = x / 100;
        if (!s.pending.empty() && priority(s.pending.last().op) == 1)
            y *= s.pending.last().left;
    } else if (k == QLatin1String("sin"))
        y = std::sin(radians);
    else if (k == QLatin1String("cos"))
        y = std::cos(radians);
    else if (k == QLatin1String("tan"))
        y = std::abs(std::cos(radians)) < 1e-15 ? NAN : std::tan(radians);
    else if (k == QLatin1String("asin"))
        y = std::asin(x) / angle;
    else if (k == QLatin1String("acos"))
        y = std::acos(x) / angle;
    else if (k == QLatin1String("atan"))
        y = std::atan(x) / angle;
    else if (k == QLatin1String("ln"))
        y = std::log(x);
    else if (k == QLatin1String("log"))
        y = std::log10(x);
    else if (k == QStringLiteral("10ˣ"))
        y = std::pow(10, x);
    else if (k == QStringLiteral("eˣ"))
        y = std::exp(x);
    else if (k == QLatin1String("n!"))
        y = x >= 0 && x <= 170 && x == std::floor(x) ? std::tgamma(x + 1) : NAN;
    else if (k == QLatin1String("|x|"))
        y = std::abs(x);
    else
        return;

    if (m_degrees
        && ((k == QLatin1String("sin") && std::remainder(x, 180) == 0)
            || (k == QLatin1String("cos") && std::abs(std::remainder(x, 180)) == 90)
            || (k == QLatin1String("tan") && std::remainder(x, 180) == 0)))
        y = 0;
    s.caption = (k == QStringLiteral("π") || k == QLatin1String("e")) ? k : k + QLatin1Char('(') + display(mode) + QLatin1Char(')');
    s.repeat = {};
    enter(s, y);
}
