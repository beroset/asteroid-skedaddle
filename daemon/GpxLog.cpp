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
#include <format>
#include <string_view>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QSaveFile>
#include "GpxLog.h"

namespace {
std::string isoUtc(const QDateTime& when)
{
    return when.toUTC().toString(Qt::ISODateWithMs).toStdString();
}

// GPX has no way to say "unknown", so an unknown altitude is left out.
std::string elevation(const QGeoCoordinate& where, std::string_view indent)
{
    return std::isfinite(where.altitude())
        ? std::format("{}<ele>{:.1f}</ele>\n", indent, where.altitude()) : std::string{};
}
}

GpxLog::~GpxLog()
{
    if (isOpen())
        close();
}

bool GpxLog::open(const QDateTime& start)
{
    const QString dirPath = QDir::homePath() + "/runlogs";
    if (!QDir().mkpath(dirPath)) {
        qWarning() << "Failed to create directory" << dirPath;
        return false;
    }
    const std::string dir{dirPath.toStdString()};
    const std::string timestamp{start.toLocalTime().toString("yyyy-MM-dd_HH-mm-ss").toStdString()};
    filepath = std::format("{}/runlog_{}.gpx", dir, timestamp);
    filepathwp = std::format("{}/waypoints_{}.gpx", dir, timestamp);
    static constexpr std::string_view header{R"(<?xml version="1.0" encoding="UTF-8"?>
<gpx version="1.1" creator="AsteroidGPX" xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance" xsi:schemaLocation="http://www.topografix.com/GPX/1/1 http://www.topografix.com/GPX/1/1/gpx.xsd http://www.garmin.com/xmlschemas/TrackPointExtension/v1 http://www.garmin.com/xmlschemas/TrackPointExtensionv1.xsd" xmlns="http://www.topografix.com/GPX/1/1" xmlns:gpxtpx="http://www.garmin.com/xmlschemas/TrackPointExtension/v1">
  <metadata>
    <time>)"};
    static constexpr std::string_view trkopen{R"(</time>
  </metadata>
  <trk>
    <name>Run</name>
    <type>running</type>
    <trkseg>
)"};
    out.open(filepath);
    outwp.open(filepathwp);
    if (!out.is_open() || !outwp.is_open()) {
        qWarning() << "Cannot write" << path();
        out.close();
        outwp.close();
        return false;
    }
    out << header << isoUtc(start) << trkopen;
    writeFooter();
    return out.good();
}

void GpxLog::writeFooter()
{
    // The next point overwrites this; every point is longer than the footer.
    const auto end = out.tellp();
    out << "    </trkseg>\n  </trk>\n</gpx>\n" << std::flush;
    out.seekp(end);
}

bool GpxLog::logSegment(const QDateTime& when, const QGeoCoordinate& where, int satellites, int heartrate)
{
    if (!out.is_open())
        return false;
    out << std::format(R"(      <trkpt lat="{:.6f}" lon="{:.6f}">
{}        <time>{}</time>
        <sat>{}</sat>
)", where.latitude(), where.longitude(), elevation(where, "        "), isoUtc(when), satellites);
    if (heartrate > 0) {
        out << std::format(R"(        <extensions>
          <gpxtpx:TrackPointExtension>
              <gpxtpx:hr>{}</gpxtpx:hr>
          </gpxtpx:TrackPointExtension>
        </extensions>
)", heartrate);
    }
    out << "      </trkpt>\n";
    writeFooter();
    return out.good();
}

bool GpxLog::logWaypoint(const QDateTime& when, const QGeoCoordinate& where, int satellites)
{
    if (!outwp.is_open())
        return false;
    outwp << std::format(R"(  <wpt lat="{:.6f}" lon="{:.6f}">
{}    <time>{}</time>
    <sat>{}</sat>
  </wpt>
)", where.latitude(), where.longitude(), elevation(where, "    "), isoUtc(when), satellites) << std::flush;
    return outwp.good();
}

bool GpxLog::close()
{
    if (!out.is_open())
        return false;
    const bool written = out.good() && outwp.good();
    out.close();
    outwp.close();

    // GPX wants waypoints ahead of the track, so they are merged in at the end
    const QString trackName{QString::fromStdString(filepath)};
    QFile fwpt(QString::fromStdString(filepathwp));
    if (!fwpt.open(QFile::ReadOnly)) {
        qWarning() << "Could not open waypoint file";
        return false;
    }
    const QByteArray waypoints = fwpt.readAll();
    fwpt.close();
    if (!waypoints.isEmpty()) {
        QFile ftrk(trackName);
        if (!ftrk.open(QFile::ReadOnly)) {
            qWarning() << "Could not open track file";
            return false;
        }
        QByteArray track = ftrk.readAll();
        ftrk.close();
        const auto at = track.indexOf("  <trk>");
        if (at < 0)
            return false;
        track.insert(at, waypoints);
        QSaveFile merged(trackName);
        if (!merged.open(QFile::WriteOnly) || merged.write(track) != track.size() || !merged.commit()) {
            qWarning() << "Could not merge waypoints into" << trackName;
            return false;
        }
    }
    fwpt.remove();
    return written;
}
