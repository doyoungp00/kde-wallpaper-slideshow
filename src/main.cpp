#include "app.h"
#include "dbusinterface.h"
#include "imageprovider.h"
#include "playbackcontroller.h"
#include "traycontroller.h"

#include <KAboutData>
#include <KConfigGroup>
#include <KDBusService>
#include <KGlobalAccel>
#include <KSharedConfig>
#include <KSignalHandler>
#include <QAction>
#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>
#include <QImageReader>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickStyle>
#include <QQuickWindow>

#include <clocale>
#include <csignal>

namespace
{
// Moves settings from the first release's per-topic groups into the default
// profile and the General group, without overwriting anything already set there.
void migrateConfig()
{
    KSharedConfig::Ptr config = KSharedConfig::openConfig(QStringLiteral("kde-wallpaper-slideshowrc"));
    KConfigGroup profile = config->group(QStringLiteral("Profile default"));
    KConfigGroup general = config->group(QStringLiteral("General"));
    const QStringList appWide{QStringLiteral("watchChanges"),
                              QStringLiteral("autostart"),
                              QStringLiteral("disabledScreens"),
                              QStringLiteral("pauseOnLock"),
                              QStringLiteral("pauseOnFullscreen")};
    bool migrated = false;
    for (const char *name : {"Library", "Playback", "Display", "SmartDuration", "Video", "Playlist", "EdgeControls", "Power"}) {
        KConfigGroup old = config->group(QLatin1String(name));
        if (!old.exists()) {
            continue;
        }
        const QMap<QString, QString> entries = old.entryMap();
        for (auto it = entries.cbegin(); it != entries.cend(); ++it) {
            if (it.key() == QLatin1String("folder")) {
                if (!profile.hasKey("folders")) {
                    profile.writePathEntry("folders", QStringList{old.readPathEntry("folder", QString())});
                }
            } else if (it.key() == QLatin1String("sameOnAllScreens")) {
                if (!general.hasKey("separateScreens")) {
                    general.writeEntry("separateScreens", !old.readEntry("sameOnAllScreens", true));
                }
            } else {
                KConfigGroup &target = appWide.contains(it.key()) ? general : profile;
                if (!target.hasKey(it.key())) {
                    target.writeEntry(it.key(), it.value());
                }
            }
        }
        old.deleteGroup();
        migrated = true;
    }
    if (migrated) {
        config->syncNow();
    }
}

// Compiles the top-level QML components, which resolves every import and type they
// use, without creating them. The updater runs this on a downloaded build before it
// installs it.
int runSelfTest()
{
    QQmlEngine engine;
    for (const char *name : {"SettingsWindow", "ScreenRenderer", "OverlayUI"}) {
        QQmlComponent component(&engine, "Slideshow", name);
        if (!component.isReady()) {
            qCritical("Cannot load %s: %s", name, qPrintable(component.errorString()));
            return 1;
        }
    }
    return 0;
}
}

int main(int argc, char **argv)
{
    // MpvQt renders through OpenGL.
    QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);
    QApplication application(argc, argv);
    // libmpv requires C number formatting.
    std::setlocale(LC_NUMERIC, "C");
    QApplication::setQuitOnLastWindowClosed(false);
    // Large PNGs that need Qt's metadata or interlace handling still require
    // a full frame before scaling. Keep a finite limit for that fallback.
    QImageReader::setAllocationLimit(1024);
    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));
    }
    QApplication::setWindowIcon(QIcon::fromTheme(QStringLiteral("preferences-desktop-wallpaper")));

    KAboutData about(QStringLiteral("kde-wallpaper-slideshow"),
                     QStringLiteral("Wallpaper Slideshow"),
                     QStringLiteral(PROJECT_VERSION),
                     QStringLiteral("A slideshow drawn over the KDE Plasma wallpaper"),
                     KAboutLicense::Unknown);
    about.setOrganizationDomain("github.io");
    about.setDesktopFileName(QStringLiteral("io.github.kde-wallpaper-slideshow"));
    KAboutData::setApplicationData(about);

    QCommandLineParser parser;
    about.setupCommandLine(&parser);
    const QCommandLineOption selfTest(QStringLiteral("self-test"),
                                      QStringLiteral("Load the user interface without showing it, then exit; fails when this build can't run here."));
    parser.addOption(selfTest);
    parser.process(application);
    about.processCommandLine(&parser);
    if (parser.isSet(selfTest)) {
        return runSelfTest();
    }

    // A second launch hands over to the running instance and exits here.
    KDBusService service(KDBusService::Unique);
    migrateConfig();

    QQmlEngine engine;
    engine.addImageProvider(QStringLiteral("media"), new MediaImageProvider);
    auto *app = new App(&engine);
    new DBusInterface(app);
    // Before anything asks for a controller, so they all resume from the state file.
    app->start();
    new TrayController(app);
    QObject::connect(&service, &KDBusService::activateRequested, app, &App::showSettings);

    KSignalHandler::self()->watchSignal(SIGTERM);
    KSignalHandler::self()->watchSignal(SIGINT);
    QObject::connect(KSignalHandler::self(), &KSignalHandler::signalReceived, app, &App::quit);

    // Registered without default keys; assign them in System Settings > Shortcuts.
    auto addShortcut = [app](const char *name, const QString &text, auto slot) {
        auto *action = new QAction(text, app);
        action->setObjectName(QLatin1String(name));
        QObject::connect(action, &QAction::triggered, app, slot);
        KGlobalAccel::setGlobalShortcut(action, QList<QKeySequence>());
    };
    addShortcut("next", QStringLiteral("Next Image"), [app] {
        app->withPrimary(&PlaybackController::next);
    });
    addShortcut("previous", QStringLiteral("Previous Image"), [app] {
        app->withPrimary(&PlaybackController::previous);
    });
    addShortcut("toggle-pause", QStringLiteral("Play/Pause"), &App::togglePause);
    addShortcut("toggle-hidden", QStringLiteral("Hide/Show Slideshow"), &App::toggleHidden);

    const int result = QApplication::exec();
    delete app;
    return result;
}
