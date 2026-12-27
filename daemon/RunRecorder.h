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
#ifndef RUNRECORDER_H
#define RUNRECORDER_H
#include <QDateTime>
#include <QDBusContext>
#include <QDBusServiceWatcher>
#include <QGeoCoordinate>
#include <QGeoPositionInfoSource>
#include <QGeoSatelliteInfoSource>
#include <QObject>
#include <QSet>
#include <QTimer>
#include <QVariantMap>
#include "Announcer.h"
#include "GpxLog.h"
#include "HeartRate.h"
#include "Mce.h"

/*
 * Owns a run from start to finish, and is the object published on D-Bus.
 *
 * There are three states:
 *   idle       GPS off, watch may sleep.
 *   standby    GPS on and watch kept awake so that satellites can be acquired
 *              before the run starts. Limited to standbyLimit once the display
 *              has gone off, and ends with the display after a run.
 *   recording  GPS on and watch kept awake until stopped.
 *
 * The user interface can not be relied on to stay around: the launcher closes
 * the foreground application 5 seconds after the display goes off.
 */
class RunRecorder : public QObject, protected QDBusContext {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.asteroid.Skedaddle")
public:
    // takes ownership of the sources; either may be null
    RunRecorder(QGeoPositionInfoSource *position, QGeoSatelliteInfoSource *satellites,
                bool keepaliveAllowed, QObject *parent = nullptr);
    ~RunRecorder();

public slots:
    // Called by a user interface when it starts. Turns the GPS on.
    Q_SCRIPTABLE QVariantMap Attach();
    Q_SCRIPTABLE void SetOptions(bool useMiles, int announce);
    Q_SCRIPTABLE bool Start();
    Q_SCRIPTABLE bool Stop();
    Q_SCRIPTABLE bool Waypoint();
    Q_SCRIPTABLE QVariantMap Status();
signals:
    // Once per second, but only while there is somebody to look at it
    Q_SCRIPTABLE void StatusChanged(const QVariantMap& status);
private:
    void clientGone(const QString& service);
    void displayChanged(bool on);
    void positionUpdated(const QGeoPositionInfo& info);
    void setStandby(bool on);
    void applyState();
    void publish();
    bool hasFix() const;
    qint64 elapsedMs() const;
    void logSummary() const;

    Mce m_mce;
    Announcer m_announcer;
    GpxLog m_gpx;
    QGeoPositionInfoSource *m_position;
    QGeoSatelliteInfoSource *m_satellites;
    HeartRate m_hrm;
    QDBusServiceWatcher m_clientWatcher;
    QSet<QString> m_clients;
    QTimer m_standbyTimer;
    QTimer m_publishTimer;
    QTimer m_quitTimer;

    bool m_standby = false;
    bool m_finished = false;        // a run has ended since the user interface started
    bool m_recording = false;
    bool m_sensorsOn = false;

    int m_satsUsed = 0;
    int m_satsVisible = 0;
    int m_fixes = 0;                // consecutive
    QGeoCoordinate m_here;
    QDateTime m_lastTimestamp;      // of the last report, whether usable or not
    qint64 m_fixAt = -1;            // boot time in ms of the last usable fix

    // the run
    double m_km = 0;
    qint64 m_startedAt = 0;         // boot time in ms
    qint64 m_startedAwake = 0;      // same instant, on the clock that stops in suspend
    qint64 m_loggedAt = 0;          // boot time in ms of the last logged point
    QGeoCoordinate m_lastLogged;
    int m_points = 0;
    qint64 m_longestGap = 0;
    qint64 m_duration = 0;          // of a finished run
};
#endif // RUNRECORDER_H
