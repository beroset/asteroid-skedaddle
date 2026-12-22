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
#ifndef ANNOUNCER_H
#define ANNOUNCER_H
#include <QString>
#include <memory>
#include "Voice.h"

/*
 * Keeps track of splits and speaks them.
 */
class Announcer {
public:
    // matches the values stored in /skedaddle/announce
    enum Frequency { Off = 0, EveryHalf = 1, EveryWhole = 2 };
    void setOptions(bool miles, int frequency);
    void reset();
    void update(double km, qint64 elapsedMs);
    void satellitesAcquired();
private:
    // one of these per unit, so that the unit can be changed during a run
    struct Splits {
        double unitsPerKm;
        int halves = 0;             // half units completed
        qint64 lastHalf = 0;        // elapsed ms at the last half or whole unit
        qint64 lastWhole = 0;       // elapsed ms at the last whole unit
    };
    void advance(Splits& splits, double km, qint64 elapsedMs, bool speakIt);
    QString describe(int halves, qint64 elapsedMs, qint64 paceMs) const;
    void speak(const QString& message);

    std::unique_ptr<Voice> m_voice;
    bool m_voiceFailed = false;
    bool m_miles = false;
    int m_frequency = Off;
    Splits m_kmSplits{1.0};
    Splits m_mileSplits{0.621371};
};
#endif // ANNOUNCER_H
