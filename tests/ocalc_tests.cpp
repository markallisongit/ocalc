#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalServer>
#include <QLocalSocket>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QtTest>

#include "app_session.h"
#include "backend.h"
#include "preferences_store.h"
#include "theme.h"
#include "translator.h"
#include "unit_converter.h"

namespace {

bool write(const QString &path, const QByteArray &contents) {
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(contents) == contents.size();
}

int lines(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll().count('\n') : 0;
}

// The window's item with this objectName. What a Repeater, ListView or Loader
// makes isn't a QObject child of the window, so findChild never finds it; walk
// the items instead. Popups aren't items: find those with findChild.
QQuickItem *item(QQuickItem *from, const QString &name) {
    for (auto *child : from->childItems()) {
        if (child->objectName() == name)
            return child;
        if (auto *found = item(child, name))
            return found;
    }
    return nullptr;
}

// A hyprctl that answers with response.json beside it and counts its calls.
QString fakeHyprctl(const QString &directory) {
    const QString command = directory + "/hyprctl";
    write(command, "#!/bin/bash\necho >> '" + directory.toUtf8() + "/calls'\ncat '" + directory.toUtf8()
                       + "/response.json'\n");
    QFile::setPermissions(command, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    return command;
}

QJsonObject readCatalog(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).object() : QJsonObject();
}

// The placeholders in a text, sorted: %1 to %99, and the count (%n, %Ln).
QStringList placeholders(const QString &text) {
    static const QRegularExpression placeholder("%L?(?:[1-9][0-9]?|n)");
    QStringList found;
    for (auto it = placeholder.globalMatch(text); it.hasNext();)
        found << it.next().captured();
    found.sort();
    return found;
}

// Every text the sources hand to qsTr() or tr(), and whether a call passes it
// a count. It walks the code a token at a time, so a string never hides a
// comment or the other way round, C++'s adjacent literals join, and QML's
// single quotes count. A text that isn't a literal can't be in a catalog.
QMap<QString, bool> translatables(const QString &folder, QStringList *problems) {
    QMap<QString, bool> found;
    for (const QFileInfo &info : QDir(folder).entryInfoList({"*.qml", "*.js", "*.cpp", "*.h"}, QDir::Files)) {
        QFile file(info.filePath());
        if (!file.open(QIODevice::ReadOnly))
            continue;
        const QString code = QString::fromUtf8(file.readAll());
        qsizetype i = 0;
        auto literal = [&](QString *text) {
            const QChar quote = code[i++];
            for (; i < code.size() && code[i] != quote; ++i) {
                if (code[i] == '\\' && i + 1 < code.size()) {
                    const QChar escaped = code[++i];
                    const int digits = escaped == 'u' ? 4 : escaped == 'x' ? 2 : 0;
                    bool hex = false;
                    const ushort unit = code.mid(i + 1, digits).toUShort(&hex, 16);
                    if (digits && hex) {
                        *text += QChar(unit);
                        i += digits;
                    } else {
                        *text += escaped == 'n' ? QChar('\n') : escaped == 't' ? QChar('\t') : escaped;
                    }
                } else {
                    *text += code[i];
                }
            }
            ++i;
        };
        auto skipSpace = [&] {
            while (i < code.size() && code[i].isSpace())
                ++i;
        };
        while (i < code.size()) {
            const QChar c = code[i];
            if (code.mid(i, 2) == "//") {
                i = code.indexOf('\n', i);
                if (i < 0)
                    break;
            } else if (code.mid(i, 2) == "/*") {
                i = code.indexOf("*/", i + 2);
                if (i < 0)
                    break;
                i += 2;
            } else if (c == '"' || c == '\'') {
                QString skipped;
                literal(&skipped);
            } else if (c.isLetter() || c == '_') {
                const qsizetype start = i;
                while (i < code.size() && (code[i].isLetterOrNumber() || code[i] == '_'))
                    ++i;
                const QString word = code.mid(start, i - start);
                skipSpace();
                if ((word != "qsTr" && word != "tr" && word != "QT_TR_NOOP") || i >= code.size() || code[i] != '(')
                    continue;
                ++i;
                skipSpace();
                if (i >= code.size() || (code[i] != '"' && code[i] != '\'')) {
                    *problems << info.fileName() + ": not a literal: " + code.mid(start, 40);
                    continue;
                }
                QString text;
                do {
                    literal(&text);
                    skipSpace();
                } while (i < code.size() && code[i] == '"');
                // The arguments after the text, to the call's closing parenthesis.
                int depth = 0, commas = 0;
                while (i < code.size()) {
                    const QChar d = code[i];
                    if (d == '"' || d == '\'') {
                        QString skipped;
                        literal(&skipped);
                        continue;
                    }
                    if (d == '(' || d == '[' || d == '{')
                        ++depth;
                    else if ((d == ')' || d == ']' || d == '}') && depth-- == 0)
                        break;
                    else if (d == ',' && depth == 0)
                        ++commas;
                    ++i;
                }
                found[text] = found.value(text) || commas >= 2;
            } else {
                ++i;
            }
        }
    }
    return found;
}

} // namespace

class OcalcTests : public QObject {
    Q_OBJECT

private slots:
    void initTestCase() { QQuickStyle::setStyle("Material"); }

    void calculation() {
        Backend b;
        auto run = [&](QString keys) {
            for (auto k : keys.split(' ')) b.press(k);
            return b.display();
        };
        QCOMPARE(run("2 + 3 × 4 ="), "20");
        QCOMPARE(run("="), "80");
        QCOMPARE(run("2 0 0 + 1 0 % ="), "220");
        QCOMPARE(run("MS C 4 + MR ="), "224");
        QCOMPARE(run("1 ÷ 0 ="), "Math error");
        QCOMPARE(run("7 +"), "7");
        b.setMode(Backend::Scientific);
        QCOMPARE(run("2 + 3 × 4 ="), "14");
        QCOMPARE(run("( 2 + 3 ) ^ 2 ="), "25");
        QCOMPARE(run("3 0 sin"), "0.5");
        QCOMPARE(run("5 n!"), "120");
        QCOMPARE(run("9 0 cos"), "0");
        QCOMPARE(run("9 0 tan"), "Math error");
        QCOMPARE(run("1 + 2 × 3 ^ 2 ="), "19");
        QCOMPARE(run("9 ± √"), "Math error");
        b.setMode(Backend::Standard);
        QCOMPARE(run("3 ="), "10");
        b.recall(2);
        QCOMPARE(b.display(), "25");
        QCOMPARE(run("0 . 1 + 0 . 2 − 0 . 3 ="), "0");
        QCOMPARE(run("C − 4 × 3 ="), "-12");
    }

    void calculatorStructuredHistoryAndModeRules() {
        Backend b;
        // Standard mode ignores scientific-only keys: '(', ')', '^'.
        for (const auto &k : QStringList{"(", "2", "+", "3", ")", "="})
            b.press(k);
        QCOMPARE(b.display(), "5");
        QCOMPARE(b.history().size(), 1);
        const QVariantMap entry = b.history().first().toMap();
        QCOMPARE(entry.value("expression").toString(), "2 + 3");
        QCOMPARE(entry.value("result").toString(), "5");
        QCOMPARE(entry.value("text").toString(), "2 + 3 = 5");

        b.press("C");
        for (const auto &k : QStringList{"2", "^", "3", "="})
            b.press(k);
        QCOMPARE(b.display(), "23");

        b.clearHistory();
        QVERIFY(b.history().isEmpty());

        QVERIFY(b.degrees());
        b.toggleAngleUnit();
        QVERIFY(!b.degrees());
    }

    void conversions() {
        Backend b;
        b.setMode(Backend::Convert);
        b.press("1");
        b.swapUnits();
        QCOMPARE(b.output(),"1.609344");
        b.setCategory(1);
        b.press("0");
        b.press("0");
        QVERIFY(qAbs(b.output().toDouble()-62.13711922)<1e-7);
        b.setCategory(2);
        QCOMPARE(b.output(),"212");
        b.press("C");
        b.press("4"); b.press("0"); b.press("±");
        QCOMPARE(b.output(),"-40");
        // Minus flips sign in Convert mode.
        b.press("−");
        QCOMPARE(b.display(), "40");
        for (int group = 0; group < b.categories().size(); group++) {
            b.setCategory(group);
            for (int i = 1; i < b.units().size(); i++) {
                b.setToUnit(i);
                bool ok;
                b.output().toDouble(&ok);
                QVERIFY(ok);
            }
        }
    }

    void bidirectionalConversion() {
        Backend b;
        b.setMode(Backend::Convert);
        b.setCategory(2);
        b.press("1");
        b.press("00");
        QCOMPARE(b.output(), "212");
        b.editSide(true);
        QCOMPARE(b.display(), "212");
        b.press("3");
        b.press("2");
        QCOMPARE(b.output(), "0");
        b.editSide(false);
        QCOMPARE(b.display(), "0");
        b.setFromUnit(1);
        QCOMPARE(b.to(), 0);
        QCOMPARE(b.from(), 1);
        QCOMPARE(b.categories().size(), UnitConverter::categoryCount());
        for (int i = 0; i < b.categories().size(); i++) {
            b.setCategory(i);
            QCOMPARE(b.names().size(), b.units().size());
        }
    }

    void remembersLastMode() {
        QTemporaryDir dir;
        const QString settingsPath = dir.filePath("ocalc.conf");

        // Defaults to Standard (0) when no saved state exists.
        {
            Backend b(settingsPath);
            QCOMPARE(b.mode(), 0);
            b.setMode(Backend::Scientific);
            QCOMPARE(b.mode(), 1);
        }
        // Restores Scientific (1), then persists Convert (2) with Temperature
        // category (2), units, swap, and active side.
        {
            Backend b(settingsPath);
            QCOMPARE(b.mode(), 1);
            b.setMode(Backend::Convert);
            b.setCategory(2);
            b.setToUnit(2);
            b.swapUnits();
            b.editSide(true);
            QCOMPARE(b.category(), 2);
            QCOMPARE(b.from(), 2);
            QCOMPARE(b.to(), 0);
            QCOMPARE(b.reverse(), true);
        }
        {
            Backend b(settingsPath);
            QCOMPARE(b.mode(), 2);
            QCOMPARE(b.category(), 2);
            QCOMPARE(b.from(), 2);
            QCOMPARE(b.to(), 0);
            QCOMPARE(b.reverse(), true);
        }
        // Out-of-range or invalid saved values fall back to defaults.
        QVERIFY(write(settingsPath, "[General]\nmode=99\ncategory=99\nfrom=99\nto=99\n"));
        {
            Backend b(settingsPath);
            QCOMPARE(b.mode(), 0);
            QCOMPARE(b.category(), 0);
            QCOMPARE(b.from(), 0);
            QCOMPARE(b.to(), 1);
        }
        QVERIFY(write(settingsPath, "[General]\nmode=invalid\ncategory=bad\nfrom=bad\nto=bad\n"));
        {
            Backend b(settingsPath);
            QCOMPARE(b.mode(), 0);
            QCOMPARE(b.category(), 0);
            QCOMPARE(b.from(), 0);
            QCOMPARE(b.to(), 1);
        }
        // Identical saved units are normalized so from != to.
        QVERIFY(write(settingsPath, "[General]\nmode=2\ncategory=2\nfrom=0\nto=0\n"));
        {
            Backend b(settingsPath);
            QCOMPARE(b.from(), 0);
            QCOMPARE(b.to(), 1);
        }
    }

    void preferencesStoreRoundTrips() {
        QTemporaryDir dir;
        PreferencesStore store(dir.filePath("prefs.conf"));
        const AppPreferences expected{2, {4, 3, 1, true}};
        store.save(expected);
        QCOMPARE(store.load(), expected);
    }

    void themeFallsBack() {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QColor("#FFD60A"));
        QCOMPARE(theme.accentForeground(), QColor("black"));
        QVERIFY(!theme.light());
        QCOMPARE(theme.textSize(), 12);
        QCOMPARE(theme.radius(), 0);
        QVERIFY(theme.muted().isValid());
        QVERIFY(theme.ink().isValid());
        QVERIFY(theme.clearInk().isValid());
    }

    void themeReadsShellTextSizeFromInjectedConfig() {
        QTemporaryDir dir, configDir;
        QVERIFY(QDir(dir.path()).mkpath("theme"));
        QVERIFY(write(dir.path() + "/theme/shell.toml", "[font]\nbase-size=15\n"));

        Theme theme(dir.path(), nullptr, {}, {}, configDir.path());
        QCOMPARE(theme.textSize(), 15);

        // User config overrides theme default and clamps to [9, 24].
        QVERIFY(write(configDir.filePath("shell.toml"), "[font]\nbase-size=30\n"));
        QTRY_COMPARE(theme.textSize(), 24);
    }

    void themeReadsThePalette() {
        QTemporaryDir dir;
        QVERIFY(QDir(dir.path()).mkpath("theme"));
        QVERIFY(write(dir.path() + "/theme/colors.toml", "mode = \"light\"\n"
                                                         "theme_type = \"dark\"\n"
                                                         "accent = \"#112233\"\n"
                                                         "bg = #fafafa # paper\n"
                                                         "foreground = '#202020'\n"
                                                         "color1 = \"#aa0000\"\n"));

        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QColor("#112233"));
        QCOMPARE(theme.accentForeground(), QColor("white"));
        QCOMPARE(theme.background(), QColor("#fafafa"));
        QCOMPARE(theme.foreground(), QColor("#202020"));
        QCOMPARE(theme.colors().value("red").value<QColor>(), QColor("#aa0000"));
        QVERIFY(theme.light());
    }

    void themeAsksHyprlandAgainOnlyWhenItReloads() {
        // The fake Hyprland lives outside the theme directory, whose changes
        // the Theme also follows.
        QTemporaryDir dir, hypr;
        const QString command = fakeHyprctl(hypr.path());
        QVERIFY(write(hypr.filePath("response.json"), "{\"int\":4}"));
        QLocalServer events;
        QVERIFY(events.listen(hypr.filePath("events.sock")));

        // Once on start, and once more when the event socket connects.
        Theme theme(dir.path(), nullptr, command, events.fullServerName());
        QTRY_VERIFY(events.hasPendingConnections());
        QLocalSocket *hyprland = events.nextPendingConnection();
        QTRY_COMPARE(lines(hypr.filePath("calls")), 2);
        QTRY_COMPARE(theme.radius(), 4);

        QVERIFY(write(hypr.filePath("response.json"), "{\"int\":10}"));
        QTest::qWait(300);
        QCOMPARE(lines(hypr.filePath("calls")), 2);
        // Events arrive in pieces; only a whole configreloaded line counts.
        hyprland->write("activewindow>>kitty,~\nconfigrel");
        hyprland->flush();
        QTest::qWait(100);
        QCOMPARE(lines(hypr.filePath("calls")), 2);
        hyprland->write("oaded>>\n");
        QTRY_COMPARE(theme.radius(), 10);
        QCOMPARE(lines(hypr.filePath("calls")), 3);
    }

    void themeReachesHyprlandOnceItListens() {
        QTemporaryDir dir, hypr;
        const QString command = fakeHyprctl(hypr.path());
        QVERIFY(write(hypr.filePath("response.json"), "{\"int\":4}"));
        Theme theme(dir.path(), nullptr, command, hypr.filePath("events.sock"));
        QTRY_COMPARE(theme.radius(), 4);

        QVERIFY(write(hypr.filePath("response.json"), "{\"int\":8}"));
        QLocalServer events;
        QVERIFY(events.listen(hypr.filePath("events.sock")));
        QTRY_VERIFY_WITH_TIMEOUT(events.hasPendingConnections(), 5000);
        QTRY_COMPARE(theme.radius(), 8);
    }

    void translatorFallsBackToEnglish() {
        QTemporaryDir dir;
        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("en"));
        QVERIFY(translator.translate("Main", "Save").isNull());
    }

    void translatorFollowsTheLanguageFile() {
        QTemporaryDir dir;
        QVERIFY(write(dir.path() + "/language", "pt-BR\n"));
        QVERIFY(write(dir.path() + "/pt.json", R"({"Save": "Guardar", "Open": "Abrir"})"));
        QVERIFY(write(dir.path() + "/pt-BR.json", R"({"Save": "Salvar"})"));

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("pt-BR"));
        QCOMPARE(translator.translate("Main", "Save"), QString("Salvar"));
        QCOMPARE(translator.translate("Main", "Open"), QString("Abrir"));
        QVERIFY(translator.translate("Main", "Quit").isNull());
    }

    void translatorSeesAFirstPick() {
        // Before the first pick there is no ~/.config/omarchy to watch.
        QTemporaryDir dir;
        QVERIFY(write(dir.path() + "/da.json", R"({"Save": "Gem"})"));
        Translator translator(dir.path() + "/omarchy/language", dir.path());
        QVERIFY(QDir(dir.path()).mkpath("omarchy"));
        QVERIFY(write(dir.path() + "/omarchy/language", "da\n"));
        QTRY_COMPARE(translator.translate("Main", "Save"), QString("Gem"));
    }

    void translatorPicksPluralForms() {
        QTemporaryDir dir;
        QVERIFY(write(dir.path() + "/language", "ru\n"));
        QVERIFY(write(dir.path() + "/en.json", R"({"%n clips": {"one": "%n clip", "other": "%n clips"},
                                                   "%n files": {"one": "%n file", "other": "%n files"}})"));
        QVERIFY(write(dir.path() + "/ru.json", R"({"%n clips": {"one": "%n клип", "few": "%n клипа", "many": "%n клипов", "other": "%n клипа"}})"));

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 21), QString("%n клип"));
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 22), QString("%n клипа"));
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 25), QString("%n клипов"));
        // An untranslated counted string falls back to English, with English rules.
        QCOMPARE(translator.translate("Main", "%n files", nullptr, 21), QString("%n files"));
    }

    void englishCatalogListsEveryString() {
        // en.json is what translators work from: every text the sources
        // translate is in it, as itself or, when counted, as its English
        // plural forms, and nothing else is.
        const QString sources = QFileInfo(QFINDTESTDATA("../src/Main.qml")).absolutePath();
        QStringList problems;
        const QMap<QString, bool> used = translatables(sources, &problems);
        const QJsonObject english = readCatalog(sources + "/i18n/en.json");
        for (auto it = used.begin(); it != used.end(); ++it) {
            const QJsonValue value = english.value(it.key());
            if (value.isUndefined())
                problems << "missing from en.json: " + it.key();
            else if (it.value() && (value.toObject().keys() != QStringList{"one", "other"}
                                    || value.toObject().value("other").toString() != it.key()))
                problems << "counted, so needs its one and other forms: " + it.key();
            else if (!it.value() && value.toString() != it.key())
                problems << "should be itself: " + it.key();
        }
        for (const QString &key : english.keys())
            if (!used.contains(key))
                problems << "in en.json but no source translates it: " + key;
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join('\n')));
    }

    void catalogsMatchTheEnglishOne() {
        // A catalog may lack a string (it shows in English meanwhile), but what
        // it has translates something in en.json, with the same placeholders,
        // and a counted string has every form its language uses.
        const QString folder = QFileInfo(QFINDTESTDATA("../src/i18n/en.json")).absolutePath();
        const QJsonObject english = readCatalog(folder + "/en.json");
        QStringList problems;
        for (const QFileInfo &file : QDir(folder).entryInfoList({"*.json"}, QDir::Files)) {
            const QString code = file.completeBaseName();
            const QJsonObject catalog = readCatalog(file.filePath());
            if (catalog.isEmpty())
                problems << code + ": not a JSON object, or empty";
            // Some languages reach a form only at a million ("many" in French).
            QSet<QString> categories{"other", Translator::pluralCategory(code, 1000000)};
            for (long long n = 0; n <= 1000; ++n)
                categories << Translator::pluralCategory(code, n);
            for (auto it = catalog.begin(); it != catalog.end(); ++it) {
                const QString where = code + ": " + it.key() + ": ";
                const QJsonValue source = english.value(it.key());
                if (source.isUndefined()) {
                    problems << where + "not in en.json";
                } else if (source.isString()) {
                    if (!it.value().isString() || it.value().toString().isEmpty())
                        problems << where + "needs a translation";
                    else if (placeholders(it.value().toString()) != placeholders(it.key()))
                        problems << where + "has other placeholders than the English";
                } else {
                    const QJsonObject forms = it.value().toObject();
                    const QStringList wanted = placeholders(source.toObject().value("other").toString());
                    for (const QString &category : categories)
                        if (forms.value(category).toString().isEmpty())
                            problems << where + "needs its " + category + " form";
                    // A form other than "other" may say its number in words.
                    for (auto form = forms.begin(); form != forms.end(); ++form) {
                        const QStringList has = placeholders(form.value().toString());
                        QStringList needed = wanted;
                        if (form.key() != "other")
                            needed.removeIf([&](const QString &p) { return p.endsWith('n') && !has.contains(p); });
                        if (has != needed)
                            problems << where + form.key() + " has other placeholders than the English";
                    }
                }
            }
        }
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join('\n')));
    }

    void windowLoadsAndAnswersTheKeyboard() {
        // Temp language, theme, config, and settings, wired through the real AppSession.
        QTemporaryDir dir;
        AppSession::Options options;
        options.languageFile = dir.path() + "/language";
        options.themeDirectory = dir.path();
        options.configDirectory = dir.path() + "/config";
        options.settingsPath = dir.path() + "/ocalc.conf";

        AppSession session(options);
        QStringList warnings;
        connect(&session.engine(), &QQmlEngine::warnings, this, [&](const QList<QQmlError> &errors) {
            for (const auto &error : errors)
                warnings << error.toString();
        });
        QVERIFY(session.load());
        auto *window = session.window();
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));
        QVERIFY(QDir(dir.path()).mkdir("theme"));

        QTest::keyClick(window, Qt::Key_7);
        QTest::keyClick(window, Qt::Key_Asterisk);
        QVERIFY(write(dir.path() + "/theme/colors.toml", "accent = #00abcd\n"));
        QTRY_COMPARE(session.theme().accent(), QColor("#00abcd"));
        QCOMPARE(window->property("accent").value<QColor>(), session.theme().accent());
        auto *key = item(window->contentItem(), "key6");
        QVERIFY(key);
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier,
                          key->mapToScene(key->boundingRect().center()).toPoint());
        QTest::keyClick(window, Qt::Key_Return);
        QCOMPARE(session.backend().display(), "42");
        QTest::keyClick(window, Qt::Key_3, Qt::ControlModifier);
        QCOMPARE(session.backend().mode(), 2);
        QTest::keyClick(window, Qt::Key_8, Qt::KeypadModifier);
        QCOMPARE(session.backend().display(), "8");
        QTest::keyClick(window, Qt::Key_C, Qt::ControlModifier);
        QTest::keyClick(window, Qt::Key_Escape);
        QTest::keyClick(window, Qt::Key_V, Qt::ControlModifier);
        QCOMPARE(session.backend().display(), "4.970969538");
        QTest::keyClick(window, Qt::Key_2, Qt::ControlModifier);
        QCOMPARE(session.backend().mode(), 1);
        auto *help = window->findChild<QObject *>("help");
        QTest::keyClick(window, '?');
        QTRY_VERIFY(help->property("opened").toBool());
        // A Material popup animates out: `opened` drops at once, `visible` after.
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!help->property("visible").toBool());

        window->resize(1450, 800);
        auto *pad = item(window->contentItem(), "pad");
        QVERIFY(pad);
        QTRY_VERIFY(pad->x() > 500 && pad->height() > 700);
        QTest::keyClick(window, Qt::Key_M, Qt::ControlModifier);
        QTRY_VERIFY(help->property("opened").toBool());
        QTest::keyClick(window, Qt::Key_Down);
        QTest::keyClick(window, Qt::Key_Return);
        QTRY_COMPARE(session.backend().mode(), 2);
        QTRY_VERIFY(!help->property("visible").toBool());
        auto *bottom = item(window->contentItem(), "value1");
        QVERIFY(bottom);
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier,
                          bottom->mapToScene(bottom->boundingRect().center()).toPoint());
        QCOMPARE(session.backend().reverse(), true);
        QTest::keyClick(window, Qt::Key_R, Qt::ControlModifier);
        QCOMPARE(session.backend().from(), 1);
        window->resize(350, 480);
        QTRY_VERIFY(pad->x() == 0 && pad->width() > 300);
        QCOMPARE(session.backend().reverse(), true);

        // Live language switching retranslates both QML qsTr() bindings and Backend unit names via AppSession wiring.
        auto *modePicker = item(window->contentItem(), "modePicker");
        auto *unit1 = item(window->contentItem(), "unit1");
        QVERIFY(modePicker && unit1);
        QCOMPARE(modePicker->property("text").toString(), QString("Convert"));
        QCOMPARE(unit1->property("text").toString(), QString("Kilometres"));
        QVERIFY(write(dir.path() + "/language", "da\n"));
        QTRY_COMPARE(modePicker->property("text").toString(), QString("Omregn"));
        QTRY_COMPARE(unit1->property("text").toString(), QString("Kilometer"));

        QVERIFY2(warnings.isEmpty(), qPrintable(warnings.join('\n')));
    }
};

QTEST_MAIN(OcalcTests)
#include "ocalc_tests.moc"
