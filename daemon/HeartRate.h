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
#ifndef HEARTRATE_H
#define HEARTRATE_H

#ifdef WITHOUT_HRM
// AsteroidOS adds the heart rate sensor to Qt, so other computers don't have it
class HeartRate {
public:
    void start() {}
    void stop() {}
    int bpm() const { return 0; }
};
#else
#include <QtSensors/qhrmsensor.h>

/*
 * This must be a QHrmSensor and not a generic QSensor of the same type,
 * because the backend casts it to one.
 */
class HeartRate {
public:
    HeartRate()
    {
        // sensorfw stops sensors when the display goes off unless told otherwise
        m_sensor.setAlwaysOn(true);
    }
    void start() { m_sensor.start(); }
    void stop() { m_sensor.stop(); }
    int bpm() const { return m_sensor.reading() ? m_sensor.reading()->bpm() : 0; }
private:
    QHrmSensor m_sensor;
};
#endif
#endif // HEARTRATE_H
