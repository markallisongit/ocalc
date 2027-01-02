#pragma once

#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QString>

#include "backend.h"
#include "theme.h"
#include "translator.h"

class AppSession {
public:
    struct Options {
        QString languageFile;
        QString catalogDirectory;
        QString themeDirectory;
        QString configDirectory;
        QString settingsPath;
    };

    explicit AppSession(const Options &options);
    ~AppSession();

    bool load();

    Translator &translator() { return m_translator; }
    Theme &theme() { return m_theme; }
    Backend &backend() { return m_backend; }
    QQmlApplicationEngine &engine() { return m_engine; }
    QQuickWindow *window() const;

private:
    Translator m_translator;
    Theme m_theme;
    Backend m_backend;
    QQmlApplicationEngine m_engine;
};
