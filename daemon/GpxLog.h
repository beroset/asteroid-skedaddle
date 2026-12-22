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
#ifndef GPXLOG_H
#define GPXLOG_H
#include <QDateTime>
#include <QGeoCoordinate>
#include <QString>
#include <fstream>
#include <string>

/*
 * Writes a run to ~/runlogs as GPX.
 *
 * The closing tags are rewritten after every point, so the file on disk is
 * well formed at all times, even if the process never gets to call close().
 */
class GpxLog {
public:
    GpxLog() = default;
    ~GpxLog();
    GpxLog(const GpxLog&) = delete;
    GpxLog &operator=(const GpxLog&) = delete;

    bool open(const QDateTime& start);
    bool logSegment(const QDateTime& when, const QGeoCoordinate& where, int satellites, int heartrate);
    bool logWaypoint(const QDateTime& when, const QGeoCoordinate& where, int satellites);
    bool close();
    bool isOpen() const { return out.is_open(); }
    QString path() const { return QString::fromStdString(filepath); }
private:
    void writeFooter();
    std::ofstream out;
    std::ofstream outwp;
    std::string filepath;
    std::string filepathwp;
};
#endif // GPXLOG_H
