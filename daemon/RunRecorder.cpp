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
#include <algorithm>
#include <chrono>
#include <ctime>
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDebug>
#include "RunRecorder.h"

using namespace std::chrono_literals;

namespace {
// How long to keep looking for satellites with the display off
constexpr auto standbyLimit = 15min;
// How long to linger with nothing to do
constexpr auto quitDelay = 30s;
constexpr auto publishPeriod = 1s;
constexpr int updateIntervalMs = 1000;
// Reports further apart than this are not a continuous track
constexpr qint64 staleFixMs = 10000;
// Number of consecutive fixes that trigger an announcement
constexpr int acquiredThreshold = 3;

qint64 clockMs(clockid_t clock)
{
    timespec now{};
    clock_gettime(clock, &now);
    return qint64{now.tv_sec} * 1000 + now.tv_nsec / 1000000;
}

/*
 * Neither clock jumps when the time of day is set, which happens when the
 * watch is synchronized. CLOCK_MONOTONIC stops while the watch is suspended
 * and CLOCK_BOOTTIME does not, so comparing them shows time spent suspended.
 */
qint64 bootMs() { return clockMs(CLOCK_BOOTTIME); }
qint64 awakeMs() { return clockMs(CLOCK_MONOTONIC); }
}

RunRecorder::RunRecorder(QGeoPositionInfoSource *position, QGeoSatelliteInfoSource *satellites,
                         bool keepaliveAllowed, QObject *parent)
    : QObject(parent)
    , m_mce(keepaliveAllowed)
    , m_position(position)
    , m_satellites(satellites)
{
    if (m_position) {
        m_position->setParent(this);
        m_position->setPreferredPositioningMethods(QGeoPositionInfoSource::SatellitePositioningMethods);
        m_position->setUpdateInterval(updateIntervalMs);
        connect(m_position, &QGeoPositionInfoSource::positionUpdated, this, &RunRecorder::positionUpdated);
    } else {
        qWarning() << "No position source available";
    }
    if (m_satellites) {
        m_satellites->setParent(this);
        m_satellites->setUpdateInterval(updateIntervalMs);
        connect(m_satellites, &QGeoSatelliteInfoSource::satellitesInViewUpdated, this,
                [this](const QList<QGeoSatelliteInfo>& list) { m_satsVisible = list.size(); });
        connect(m_satellites, &QGeoSatelliteInfoSource::satellitesInUseUpdated, this,
                [this](const QList<QGeoSatelliteInfo>& list) { m_satsUsed = list.size(); });
    }
    m_clientWatcher.setConnection(QDBusConnection::sessionBus());
    m_clientWatcher.setWatchMode(QDBusServiceWatcher::WatchForUnregistration);
    connect(&m_clientWatcher, &QDBusServiceWatcher::serviceUnregistered, this, &RunRecorder::clientGone);
    connect(&m_mce, &Mce::displayChanged, this, &RunRecorder::displayChanged);
    connect(&m_mce, &Mce::keptAwakeChanged, this, &RunRecorder::publish);

    m_standbyTimer.setSingleShot(true);
    m_standbyTimer.setInterval(standbyLimit);
    connect(&m_standbyTimer, &QTimer::timeout, this, [this] { setStandby(false); });
    m_publishTimer.setInterval(publishPeriod);
    connect(&m_publishTimer, &QTimer::timeout, this, &RunRecorder::publish);
    m_quitTimer.setSingleShot(true);
    m_quitTimer.setInterval(quitDelay);
    connect(&m_quitTimer, &QTimer::timeout, qApp, &QCoreApplication::quit);
    applyState();
}

RunRecorder::~RunRecorder()
{
    if (m_recording)
        Stop();
    // m_mce reports the end of the keepalive session while it is being destroyed
    m_mce.disconnect(this);
}

QVariantMap RunRecorder::Attach()
{
    if (calledFromDBus()) {
        const QString client = message().service();
        m_clients.insert(client);
        m_clientWatcher.addWatchedService(client);
    }
    m_finished = false;
    setStandby(true);
    return Status();
}

void RunRecorder::clientGone(const QString& service)
{
    m_clientWatcher.removeWatchedService(service);
    m_clients.remove(service);
    /*
     * With the display on, the user closed the application and is done.
     * With the display off, it was the launcher that closed it, so carry on
     * looking for satellites until standby runs out.
     */
    if (m_clients.isEmpty() && m_mce.displayOn())
        setStandby(false);
    else
        applyState();
}

void RunRecorder::displayChanged(bool on)
{
    if (on && !m_clients.isEmpty())
        setStandby(true);
    else
        applyState();
    // Not publish(), because this must also go out when the display turns off
    emit StatusChanged(Status());
}

void RunRecorder::SetOptions(bool useMiles, int announce)
{
    m_announcer.setOptions(useMiles, announce);
}

void RunRecorder::setStandby(bool on)
{
    m_standby = on;
    applyState();
}

/*
 * Makes everything else follow from m_recording, m_standby and m_clients.
 */
void RunRecorder::applyState()
{
    const bool watched = !m_clients.isEmpty() && m_mce.displayOn();
    // Waiting for satellites in the dark is for runs that have yet to start
    if (m_finished && !watched)
        m_standby = false;
    const bool active = m_recording || m_standby;

    m_mce.setKeepAwake(active);
    if (active != m_sensorsOn) {
        m_sensorsOn = active;
        if (active) {
            m_lastTimestamp = QDateTime();
            m_fixes = 0;
            if (m_position)
                m_position->startUpdates();
            if (m_satellites)
                m_satellites->startUpdates();
            m_hrm.start();
        } else {
            if (m_position)
                m_position->stopUpdates();
            if (m_satellites)
                m_satellites->stopUpdates();
            m_hrm.stop();
            m_satsUsed = m_satsVisible = 0;
            m_fixAt = -1;
        }
    }

    // While somebody is watching there is no limit
    if (!m_standby || watched)
        m_standbyTimer.stop();
    else if (!m_standbyTimer.isActive())
        m_standbyTimer.start();

    if (!(watched && active))
        m_publishTimer.stop();
    else if (!m_publishTimer.isActive())
        m_publishTimer.start();

    if (active || !m_clients.isEmpty())
        m_quitTimer.stop();
    else if (!m_quitTimer.isActive())
        m_quitTimer.start();
}

bool RunRecorder::Start()
{
    if (m_recording || !m_gpx.open(QDateTime::currentDateTimeUtc()))
        return false;
    m_recording = true;
    m_finished = false;
    m_km = 0;
    m_points = 0;
    m_longestGap = 0;
    m_startedAt = m_loggedAt = bootMs();
    m_startedAwake = awakeMs();
    m_lastLogged = QGeoCoordinate();
    m_announcer.reset();
    qInfo() << "Recording to" << m_gpx.path();
    applyState();
    publish();
    return true;
}

bool RunRecorder::Stop()
{
    if (!m_recording)
        return false;
    m_duration = elapsedMs();
    m_longestGap = std::max(m_longestGap, bootMs() - m_loggedAt);
    logSummary();
    m_recording = false;
    m_finished = true;
    const bool saved = m_gpx.close();
    applyState();
    publish();
    return saved;
}

void RunRecorder::logSummary() const
{
    const qint64 suspended = m_duration - (awakeMs() - m_startedAwake);
    qInfo().noquote() << QStringLiteral("Recorded %1 points in %2 s, longest gap %3 s, suspended for %4 s")
        .arg(m_points)
        .arg(m_duration / 1000.0, 0, 'f', 1)
        .arg(m_longestGap / 1000.0, 0, 'f', 1)
        .arg(std::max<qint64>(suspended, 0) / 1000.0, 0, 'f', 1);
}

bool RunRecorder::Waypoint()
{
    return m_recording && hasFix()
        && m_gpx.logWaypoint(m_lastTimestamp, m_here, m_satsUsed);
}

void RunRecorder::positionUpdated(const QGeoPositionInfo& info)
{
    /*
     * The first report after starting can be a remembered position from hours
     * ago. The time of day may not be set, so age can not be judged against
     * the system clock. Instead, a report counts once it closely follows
     * another one.
     */
    const qint64 sinceLast = m_lastTimestamp.isValid() ? m_lastTimestamp.msecsTo(info.timestamp()) : -1;
    if (sinceLast == 0)
        return;
    m_lastTimestamp = info.timestamp();
    if (sinceLast < 0 || sinceLast > staleFixMs || !info.coordinate().isValid()) {
        m_fixes = 0;
        return;
    }

    m_here = info.coordinate();
    m_fixAt = bootMs();
    if (m_fixes < acquiredThreshold && ++m_fixes == acquiredThreshold)
        m_announcer.satellitesAcquired();
    if (!m_recording)
        return;

    if (!m_gpx.logSegment(info.timestamp(), m_here, m_satsUsed, m_hrm.bpm()))
        qWarning() << "Failed to write to" << m_gpx.path();
    ++m_points;
    m_longestGap = std::max(m_longestGap, m_fixAt - m_loggedAt);
    m_loggedAt = m_fixAt;
    if (m_lastLogged.isValid())
        m_km += m_lastLogged.distanceTo(m_here) / 1000;
    m_lastLogged = m_here;
    m_announcer.update(m_km, elapsedMs());
}

bool RunRecorder::hasFix() const
{
    return m_fixAt >= 0 && bootMs() - m_fixAt < staleFixMs;
}

qint64 RunRecorder::elapsedMs() const
{
    return m_recording ? bootMs() - m_startedAt : m_duration;
}

QVariantMap RunRecorder::Status()
{
    return {
        {"recording", m_recording},
        {"elapsed", elapsedMs()},
        {"distance", m_km},
        {"fix", hasFix()},
        {"satellitesUsed", m_satsUsed},
        {"satellitesVisible", m_satsVisible},
        {"heartrate", m_hrm.bpm()},
        {"keptAwake", m_mce.isKeptAwake()},
        {"displayOn", m_mce.displayOn()},
    };
}

void RunRecorder::publish()
{
    if (!m_clients.isEmpty() && m_mce.displayOn())
        emit StatusChanged(Status());
}
