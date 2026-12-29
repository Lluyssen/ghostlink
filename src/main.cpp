#include "app/Autostart.h"
#include "ui/AppIcon.h"
#include "ui/MainWindow.h"
#include "ui/Theme.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QLocalServer>
#include <QLocalSocket>
#include <QPalette>
#include <QStyleFactory>
#include <QTimer>

#include <unistd.h>

using namespace ghostlink;

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("ghostlink"));
    QApplication::setApplicationDisplayName(QStringLiteral("GhostLink"));
    QApplication::setApplicationVersion(QStringLiteral(GHOSTLINK_VERSION));
    QApplication::setDesktopFileName(QStringLiteral("io.github.lluyssen.GhostLink"));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("Client graphique non officiel pour les profils OpenVPN CyberGhost."));
    parser.addHelpOption();
    parser.addVersionOption();
    QCommandLineOption hidden(QStringLiteral("hidden"),
                              QStringLiteral("Démarrer réduit dans la barre système."));
    QCommandLineOption enableAutostart(QStringLiteral("enable-autostart"),
                                       QStringLiteral("Afficher l'icône à chaque ouverture de session, puis quitter."));
    QCommandLineOption disableAutostart(QStringLiteral("disable-autostart"),
                                        QStringLiteral("Ne plus démarrer à l'ouverture de session, puis quitter."));
    parser.addOptions({hidden, enableAutostart, disableAutostart});
    parser.process(app);

    if (parser.isSet(enableAutostart) || parser.isSet(disableAutostart)) {
        const bool on = parser.isSet(enableAutostart);
        if (!autostart::setEnabled(on))
            return 1;
        qInfo("%s", qPrintable(on ? QStringLiteral("Démarrage automatique activé : ") + autostart::entryPath()
                                  : QStringLiteral("Démarrage automatique désactivé.")));
        return 0;
    }

    // Single instance: a second launch just brings the first window up.
    // (Skipped by the screenshot aid so it can run next to a real instance.)
    const QString shot = qEnvironmentVariable("GHOSTLINK_SCREENSHOT");
    const QString serverName = shot.isEmpty()
        ? QStringLiteral("ghostlink-%1").arg(getuid())
        : QStringLiteral("ghostlink-shot-%1").arg(getuid());
    {
        QLocalSocket probe;
        probe.connectToServer(serverName);
        if (probe.waitForConnected(300)) {
            probe.write("show");
            probe.waitForBytesWritten(300);
            return 0;
        }
    }
    QLocalServer::removeServer(serverName);
    QLocalServer server;
    server.setSocketOptions(QLocalServer::UserAccessOption);
    server.listen(serverName);

    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    QPalette pal;
    pal.setColor(QPalette::Window, theme::kBackground);
    pal.setColor(QPalette::WindowText, theme::kText);
    pal.setColor(QPalette::Base, theme::kCard);
    pal.setColor(QPalette::AlternateBase, theme::kCardHigh);
    pal.setColor(QPalette::Text, theme::kText);
    pal.setColor(QPalette::Button, theme::kCardHigh);
    pal.setColor(QPalette::ButtonText, theme::kText);
    pal.setColor(QPalette::Highlight, theme::kAccent);
    pal.setColor(QPalette::HighlightedText, theme::kBackground);
    pal.setColor(QPalette::ToolTipBase, theme::kCard);
    pal.setColor(QPalette::ToolTipText, theme::kText);
    pal.setColor(QPalette::PlaceholderText, theme::kMuted);
    app.setPalette(pal);
    app.setStyleSheet(theme::styleSheet());
    app.setWindowIcon(appIcon());
    app.setQuitOnLastWindowClosed(false);

    MainWindow w;
    QObject::connect(&server, &QLocalServer::newConnection, &w, [&server, &w] {
        while (QLocalSocket *s = server.nextPendingConnection()) {
            QObject::connect(s, &QLocalSocket::disconnected, s, &QObject::deleteLater);
            w.showNormal();
            w.raise();
            w.activateWindow();
        }
    });

    // With --hidden the window stays closed; it opens anyway if no tray
    // appears (see TrayController::unavailable).
    if (!parser.isSet(hidden))
        w.show();

    // Development aid: GHOSTLINK_SCREENSHOT=/path/shot.png saves the window
    // after it has loaded its profiles, then quits.
    if (!shot.isEmpty()) {
        const QString view = qEnvironmentVariable("GHOSTLINK_SCREENSHOT_CITIES");
        if (!view.isEmpty())
            QTimer::singleShot(1500, &w, [&w, view] { w.openCities(view); });
        QTimer::singleShot(view.isEmpty() ? 4000 : 12000, &w, [&w, shot] {
            w.grab().save(shot);
            QCoreApplication::exit(0);
        });
    }
    return app.exec();
}
