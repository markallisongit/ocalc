// ocalc — calculator and unit converter for Omarchy.

#include <QGuiApplication>
#include <QIcon>
#include <QKeyEvent>
#include <QKeySequence>
#include <QQuickStyle>
#include <QStandardPaths>
#include <QTimer>

#include "app_session.h"

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setApplicationName("ocalc");
    app.setApplicationVersion("1.0.0");

    // Matches the window to ocalc.desktop, so the compositor (Wayland app_id)
    // and the launcher pick up the installed icon. The compiled-in copy covers
    // a run from build/, and needs qt6-svg's icon engine.
    app.setDesktopFileName("ocalc");
    app.setWindowIcon(QIcon::fromTheme("ocalc", QIcon(":/ocalc.svg")));

    QQuickStyle::setStyle("Material");

    AppSession::Options options;
    options.settingsPath = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation) + "/ocalc.conf";
    AppSession session(options);
    if (!session.load())
        return 1;

    // `omarchy agent look app` runs the app offscreen with these set, to see
    // the window without a display: size it to OMARCHY_LOOK_SIZE when given,
    // press the keys in OMARCHY_LOOK_KEYS through the window's Shortcuts,
    // save it once it has settled, and quit.
    if (const QString shot = qEnvironmentVariable("OMARCHY_LOOK_SCREENSHOT"); !shot.isEmpty()) {
        const QStringList size = qEnvironmentVariable("OMARCHY_LOOK_SIZE").split('x');
        if (auto *window = session.window(); window && size.size() == 2)
            window->resize(size[0].toInt(), size[1].toInt());
        const QStringList keys = qEnvironmentVariable("OMARCHY_LOOK_KEYS").split(' ', Qt::SkipEmptyParts);
        for (int i = 0; i < keys.size(); ++i) {
            QTimer::singleShot(800 + i * 300, &app, [&session, key = QKeySequence(keys[i])] {
                if (key.isEmpty())
                    return;
                auto *window = session.window();
                if (!window)
                    return;
                for (auto type : {QEvent::KeyPress, QEvent::KeyRelease}) {
                    QKeyEvent event(type, key[0].key(), key[0].keyboardModifiers());
                    QCoreApplication::sendEvent(window, &event);
                }
            });
        }
        const int delay = qEnvironmentVariableIsSet("OMARCHY_LOOK_DELAY_MS")
                              ? qEnvironmentVariableIntValue("OMARCHY_LOOK_DELAY_MS")
                              : 1500;
        QTimer::singleShot(800 + keys.size() * 300 + delay, &app, [&session, shot] {
            if (auto *window = session.window())
                window->grabWindow().save(shot);
            QCoreApplication::quit();
        });
    }

    return app.exec();
}
