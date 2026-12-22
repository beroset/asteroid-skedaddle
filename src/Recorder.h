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
#ifndef RECORDER_H
#define RECORDER_H
#include <QDBusServiceWatcher>
#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <QVariantMap>

/*
 * The user interface's view of the skedaddled recording service.
 */
class Recorder : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool connected READ connected NOTIFY statusChanged)
    Q_PROPERTY(bool recording READ recording NOTIFY statusChanged)
    Q_PROPERTY(bool keptAwake READ keptAwake NOTIFY statusChanged)
    Q_PROPERTY(double distance READ distance NOTIFY statusChanged)
    Q_PROPERTY(int satellitesUsed READ satellitesUsed NOTIFY statusChanged)
    Q_PROPERTY(int satellitesVisible READ satellitesVisible NOTIFY statusChanged)
    Q_PROPERTY(int heartrate READ heartrate NOTIFY statusChanged)
    Q_PROPERTY(double elapsed READ elapsed NOTIFY elapsedChanged)
    Q_PROPERTY(bool speakMiles MEMBER m_speakMiles NOTIFY optionsChanged)
    Q_PROPERTY(int speakFrequency MEMBER m_speakFrequency NOTIFY optionsChanged)
public:
    explicit Recorder(QObject *parent = nullptr);

    bool connected() const { return m_connected; }
    bool recording() const { return m_status.value("recording").toBool(); }
    bool keptAwake() const { return m_status.value("keptAwake").toBool(); }
    double distance() const { return m_status.value("distance").toDouble(); }
    int satellitesUsed() const { return m_status.value("satellitesUsed").toInt(); }
    int satellitesVisible() const { return m_status.value("satellitesVisible").toInt(); }
    int heartrate() const { return m_status.value("heartrate").toInt(); }
    double elapsed() const;

    Q_INVOKABLE void start();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void waypoint();
signals:
    void statusChanged();
    void elapsedChanged();
    void optionsChanged();
    void waypointLogged();
    void failed(const QString& method);
private slots:
    void onStatus(const QVariantMap& status);
private:
    void attach();
    void sendOptions();
    void command(const QString& method);

    QDBusServiceWatcher m_watcher;
    QTimer m_tick;
    QTimer m_retry;
    QElapsedTimer m_sinceStatus;
    QVariantMap m_status;
    bool m_connected = false;
    bool m_speakMiles = false;
    int m_speakFrequency = 0;
};
#endif // RECORDER_H
