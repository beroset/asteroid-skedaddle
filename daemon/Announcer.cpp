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
#include <cmath>
#include <stdexcept>
#include <QDebug>
#include <QLocale>
#include <QStringList>
#include <QtGlobal>
#include "Announcer.h"

namespace {
QStringList spokenDuration(qint64 milliseconds)
{
    const int totalSeconds = static_cast<int>(milliseconds / 1000);
    const int hours = totalSeconds / 3600;
    const int minutes = (totalSeconds % 3600) / 60;
    QStringList parts;
    if (hours > 0) {
        //: Spoken elapsed hour(s)
        //% "%n hour(s)"
        parts << qtTrId("id-hours", hours);
    }
    if (hours > 0 || minutes > 0) {
        //: Spoken elapsed minute(s)
        //% "%n minute(s)"
        parts << qtTrId("id-minutes", minutes);
    }
    //: Spoken elapsed seconds(s)
    //% "%n second(s)"
    parts << qtTrId("id-second", totalSeconds % 60);
    return parts;
}
}

void Announcer::setOptions(bool miles, int frequency)
{
    m_miles = miles;
    m_frequency = frequency;
}

void Announcer::reset()
{
    m_kmSplits = {m_kmSplits.unitsPerKm};
    m_mileSplits = {m_mileSplits.unitsPerKm};
}

void Announcer::update(double km, qint64 elapsedMs)
{
    advance(m_kmSplits, km, elapsedMs, !m_miles);
    advance(m_mileSplits, km, elapsedMs, m_miles);
}

void Announcer::advance(Splits& splits, double km, qint64 elapsedMs, bool speakIt)
{
    const int halves = static_cast<int>(std::floor(2 * km * splits.unitsPerKm));
    if (halves <= splits.halves)
        return;
    const bool whole = halves % 2 == 0;
    const qint64 pace = whole ? elapsedMs - splits.lastWhole : 2 * (elapsedMs - splits.lastHalf);
    splits.halves = halves;
    splits.lastHalf = elapsedMs;
    if (whole)
        splits.lastWhole = elapsedMs;
    if (speakIt && (m_frequency == EveryHalf || (m_frequency == EveryWhole && whole)))
        speak(describe(halves, elapsedMs, pace));
}

QString Announcer::describe(int halves, qint64 elapsedMs, qint64 paceMs) const
{
    const bool whole = halves % 2 == 0;
    //: Spoken word for distance
    //% "Distance:"
    QStringList message{qtTrId("id-distance")};
    if (whole) {
        message << (m_miles
            //: integer distance in miles
            //% "%n mile(s)"
            ? qtTrId("id-int-miles", halves / 2)
            //: integer distance in km
            //% "%n kilometer(s)"
            : qtTrId("id-int-distance", halves / 2));
    } else {
        const QString distance = QLocale().toString(halves / 2.0, 'f', 1);
        message << (m_miles
            //: fractional distance in miles
            //% "%1 miles"
            ? qtTrId("id-frac-miles").arg(distance)
            //: fractional distance in km
            //% "%1 kilometers"
            : qtTrId("id-frac-distance").arg(distance));
    }
    message << ";";  // pause between spoken measurements
    //: Spoken word for an elapsed time
    //% "Time:"
    message << qtTrId("id-time") << spokenDuration(elapsedMs) << ";";
    message << (whole
        //: Spoken pace
        //% "pace"
        ? qtTrId("id-pace")
        //: Spoken split pace
        //% "split pace"
        //~ For half km or half mile
        : qtTrId("id-split-pace"));
    message << spokenDuration(paceMs);
    return message.join(' ');
}

void Announcer::satellitesAcquired()
{
    if (m_frequency != Off) {
        //: Voice message to alert that satellites are acquired
        //% "satellites acquired"
        speak(qtTrId("id-sats-acquired"));
    }
}

void Announcer::speak(const QString& message)
{
    qInfo().noquote() << "Saying:" << message;
    if (!m_voice && !m_voiceFailed) {
        // A run without a voice is better than no run at all
        try {
            m_voice = std::make_unique<Voice>();
            m_voice->setProperties(QLocale().name(), 2, 3);
        } catch (const std::runtime_error& error) {
            qWarning() << error.what();
            m_voiceFailed = true;
        }
    }
    if (m_voice)
        m_voice->say(message);
}
