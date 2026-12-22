/*
 * Copyright (C) 2025-2026 - Ed Beroset <beroset@ieee.org>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */
#include <csignal>
#include <fcntl.h>
#include <unistd.h>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDebug>
#include <QFile>
#include <QLocale>
#include <QNmeaPositionInfoSource>
#include <QNmeaSatelliteInfoSource>
#include <QSocketNotifier>
#include <QTranslator>
#include "RunRecorder.h"

namespace {
int signalPipe[2];

void onSignal(int)
{
    const char byte = 0;
    [[maybe_unused]] const auto ignored = write(signalPipe[1], &byte, 1);
}

// Lets a run be closed properly when systemd stops the service
void quitOnSignals(QCoreApplication& app)
{
    if (pipe2(signalPipe, O_CLOEXEC | O_NONBLOCK) != 0)
        return;
    auto *notifier = new QSocketNotifier(signalPipe[0], QSocketNotifier::Read, &app);
    QObject::connect(notifier, &QSocketNotifier::activated, &app, &QCoreApplication::quit);
    struct sigaction action{};
    action.sa_handler = onSignal;
    action.sa_flags = SA_RESTART;
    sigaction(SIGTERM, &action, nullptr);
    sigaction(SIGINT, &action, nullptr);
}
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("skedaddled"));
    app.setApplicationVersion(QStringLiteral(SKEDADDLE_VERSION));
    quitOnSignals(app);

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Records runs for asteroid-skedaddle"));
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption noKeepalive(QStringLiteral("no-keepalive"),
        QStringLiteral("Let the watch suspend while recording, to find out what the GPS does."));
    const QCommandLineOption nmea(QStringLiteral("nmea"),
        QStringLiteral("Replay NMEA sentences from <file> instead of using the GPS."), QStringLiteral("file"));
    parser.addOptions({noKeepalive, nmea});
    parser.process(app);

    // The spoken messages share the application's translations
    QTranslator translator;
    const QString catalog = QStringLiteral("asteroid-skedaddle");
    const QString directory = QStringLiteral(TRANSLATIONS_DIR);
    if (translator.load(QLocale(), catalog, QStringLiteral("."), directory)
            || translator.load(catalog + QStringLiteral(".en_GB"), directory))
        app.installTranslator(&translator);
    else
        qWarning() << "No translations found in" << directory;

    QGeoPositionInfoSource *position = nullptr;
    QGeoSatelliteInfoSource *satellites = nullptr;
    QFile positionFile(parser.value(nmea));
    QFile satelliteFile(parser.value(nmea));
    if (parser.isSet(nmea)) {
        if (!positionFile.open(QFile::ReadOnly) || !satelliteFile.open(QFile::ReadOnly)) {
            qCritical() << "Cannot read" << positionFile.fileName();
            return EXIT_FAILURE;
        }
        auto *replay = new QNmeaPositionInfoSource(QNmeaPositionInfoSource::SimulationMode);
        replay->setDevice(&positionFile);
        position = replay;
        auto *satelliteReplay = new QNmeaSatelliteInfoSource(QNmeaSatelliteInfoSource::UpdateMode::SimulationMode);
        satelliteReplay->setDevice(&satelliteFile);
        satellites = satelliteReplay;
    } else {
        position = QGeoPositionInfoSource::createDefaultSource(nullptr);
        satellites = QGeoSatelliteInfoSource::createDefaultSource(nullptr);
    }

    RunRecorder recorder(position, satellites, !parser.isSet(noKeepalive));
    auto bus = QDBusConnection::sessionBus();
    if (!bus.registerObject(QStringLiteral("/org/asteroid/Skedaddle"), &recorder,
                            QDBusConnection::ExportScriptableSlots | QDBusConnection::ExportScriptableSignals)
            || !bus.registerService(QStringLiteral("org.asteroid.Skedaddle"))) {
        qCritical() << "Cannot register on the session bus:" << bus.lastError().message();
        return EXIT_FAILURE;
    }
    return app.exec();
}
