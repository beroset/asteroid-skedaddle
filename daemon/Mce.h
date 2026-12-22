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
#ifndef MCE_H
#define MCE_H
#include <QObject>
#include <QTimer>

/*
 * The two things the recorder needs from MCE: a CPU keepalive session, which
 * MCE backs with a kernel wakelock, and the state of the display.
 *
 * MCE drops a keepalive session if it is not renewed within 75 seconds or if
 * the client leaves the bus, so a crash can not leave the watch awake.
 */
class Mce : public QObject {
    Q_OBJECT
public:
    explicit Mce(bool keepaliveAllowed, QObject *parent = nullptr);
    ~Mce();
    void setKeepAwake(bool on);
    // True only when MCE has confirmed the session, or when sleeping is the point
    // of the exercise. Otherwise, the user interface keeps the display on.
    bool isKeptAwake() const { return m_granted || !m_allowed; }
    bool displayOn() const { return m_displayOn; }
signals:
    void displayChanged(bool on);
    void keptAwakeChanged(bool granted);
private slots:
    void onDisplayStatus(const QString& status);
private:
    void renew();
    void setGranted(bool granted);
    QTimer m_renewTimer;
    const bool m_allowed;
    bool m_wanted = false;
    bool m_granted = false;
    bool m_displayOn = true;
};
#endif // MCE_H
