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
#include <chrono>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDebug>
#include "Recorder.h"

using namespace std::chrono_literals;

namespace {
const QString service{QStringLiteral("org.asteroid.Skedaddle")};
const QString path{QStringLiteral("/org/asteroid/Skedaddle")};

QDBusPendingCall call(const QString& method, const QVariantList& arguments = {})
{
    auto message = QDBusMessage::createMethodCall(service, path, service, method);
    message.setArguments(arguments);
    return QDBusConnection::sessionBus().asyncCall(message);
}
}

Recorder::Recorder(QObject *parent)
    : QObject(parent)
    , m_watcher(service, QDBusConnection::sessionBus(), QDBusServiceWatcher::WatchForUnregistration)
{
    m_tick.setInterval(100ms);
    connect(&m_tick, &QTimer::timeout, this, &Recorder::elapsedChanged);
    m_retry.setInterval(1s);
    m_retry.setSingleShot(true);
    connect(&m_retry, &QTimer::timeout, this, &Recorder::attach);
    connect(&m_watcher, &QDBusServiceWatcher::serviceUnregistered, this, [this] {
        m_connected = false;
        onStatus({});
        m_retry.start();
    });
    connect(this, &Recorder::optionsChanged, this, &Recorder::sendOptions);
    QDBusConnection::sessionBus().connect(service, path, service, QStringLiteral("StatusChanged"),
                                          this, SLOT(onStatus(QVariantMap)));
    attach();
}

void Recorder::attach()
{
    // This also starts the service if it is not running
    auto *watcher = new QDBusPendingCallWatcher(call(QStringLiteral("Attach")), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *finished) {
        finished->deleteLater();
        const QDBusPendingReply<QVariantMap> reply = *finished;
        if (reply.isError()) {
            qWarning() << "Cannot reach the recorder:" << reply.error().message();
            m_retry.start();
            return;
        }
        m_connected = true;
        sendOptions();
        onStatus(reply.value());
    });
}

void Recorder::sendOptions()
{
    if (m_connected)
        call(QStringLiteral("SetOptions"), {m_speakMiles, m_speakFrequency});
}

void Recorder::onStatus(const QVariantMap& status)
{
    m_status = status;
    m_sinceStatus.start();
    if (recording() && m_status.value("displayOn").toBool())
        m_tick.start();
    else
        m_tick.stop();
    emit statusChanged();
    emit elapsedChanged();
}

double Recorder::elapsed() const
{
    const double reported = m_status.value("elapsed").toDouble();
    return recording() ? reported + m_sinceStatus.elapsed() : reported;
}

void Recorder::command(const QString& method)
{
    auto *watcher = new QDBusPendingCallWatcher(call(method), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, method](QDBusPendingCallWatcher *finished) {
        finished->deleteLater();
        const QDBusPendingReply<bool> reply = *finished;
        if (reply.isError() || !reply.value()) {
            qWarning() << method << "failed" << reply.error().message();
            emit failed(method);
        } else if (method == QLatin1String("Waypoint")) {
            emit waypointLogged();
        }
    });
}

void Recorder::start() { command(QStringLiteral("Start")); }
void Recorder::stop() { command(QStringLiteral("Stop")); }
void Recorder::waypoint() { command(QStringLiteral("Waypoint")); }
