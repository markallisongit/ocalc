#include "app_session.h"

#include <QCoreApplication>
#include <QQmlContext>
#include <QUrl>

AppSession::AppSession(const Options &options)
    : m_translator(options.languageFile,
                   options.catalogDirectory.isEmpty() ? QStringLiteral(":/i18n") : options.catalogDirectory),
      m_theme(options.themeDirectory, nullptr, {}, {}, options.configDirectory),
      m_backend(options.settingsPath) {
    QCoreApplication::installTranslator(&m_translator);
    QObject::connect(&m_translator, &Translator::changed, &m_backend, &Backend::changed);
    QObject::connect(&m_translator, &Translator::changed, &m_backend, &Backend::unitsChanged);
    QObject::connect(&m_translator, &Translator::changed, &m_engine, &QQmlEngine::retranslate);
    m_engine.rootContext()->setContextProperty(QStringLiteral("translator"), &m_translator);
    m_engine.rootContext()->setContextProperty(QStringLiteral("theme"), &m_theme);
    m_engine.rootContext()->setContextProperty(QStringLiteral("backend"), &m_backend);
}

AppSession::~AppSession() {
    QCoreApplication::removeTranslator(&m_translator);
}

bool AppSession::load() {
    m_engine.load(QUrl(QStringLiteral("qrc:/Main.qml")));
    return !m_engine.rootObjects().isEmpty();
}

QQuickWindow *AppSession::window() const {
    if (m_engine.rootObjects().isEmpty())
        return nullptr;
    return qobject_cast<QQuickWindow *>(m_engine.rootObjects().constFirst());
}
