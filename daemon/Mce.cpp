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
#include "Mce.h"

using namespace std::chrono_literals;

namespace {
const QString service{QStringLiteral("com.nokia.mce")};
const QString sessionId{QStringLiteral("skedaddle")};
constexpr auto renewPeriod = 30s;

QDBusMessage request(const QString& method)
{
    return QDBusMessage::createMethodCall(service, QStringLiteral("/com/nokia/mce/request"),
                                          QStringLiteral("com.nokia.mce.request"), method);
}
}

Mce::Mce(bool keepaliveAllowed, QObject *parent)
    : QObject(parent)
    , m_allowed(keepaliveAllowed)
{
    m_renewTimer.setInterval(renewPeriod);
    connect(&m_renewTimer, &QTimer::timeout, this, &Mce::renew);

    auto bus = QDBusConnection::systemBus();
    bus.connect(service, QStringLiteral("/com/nokia/mce/signal"), QStringLiteral("com.nokia.mce.signal"),
                QStringLiteral("display_status_ind"), this, SLOT(onDisplayStatus(QString)));
    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(request(QStringLiteral("get_display_status"))), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        const QDBusPendingReply<QString> reply = *call;
        if (reply.isError())
            qWarning() << "No display status from MCE:" << reply.error().message();
        else
            onDisplayStatus(reply.value());
    });
}

Mce::~Mce()
{
    setKeepAwake(false);
}

void Mce::setKeepAwake(bool on)
{
    if (on == m_wanted)
        return;
    m_wanted = on;
    if (!m_allowed)
        return;
    if (on) {
        m_renewTimer.start();
        renew();
    } else {
        m_renewTimer.stop();
        QDBusConnection::systemBus().asyncCall(request(QStringLiteral("req_cpu_keepalive_stop")) << sessionId);
        setGranted(false);
    }
}

void Mce::renew()
{
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(
        request(QStringLiteral("req_cpu_keepalive_start")) << sessionId), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        const QDBusPendingReply<bool> reply = *call;
        if (reply.isError())
            qWarning() << "CPU keepalive refused:" << reply.error().message();
        setGranted(m_wanted && !reply.isError() && reply.value());
    });
}

void Mce::setGranted(bool granted)
{
    if (granted == m_granted)
        return;
    m_granted = granted;
    emit keptAwakeChanged(granted);
}

void Mce::onDisplayStatus(const QString& status)
{
    const bool on = status != QLatin1String("off");
    if (on == m_displayOn)
        return;
    m_displayOn = on;
    emit displayChanged(on);
}
