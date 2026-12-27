# asteroid-skedaddle
 - [Features](#features)
 - [How to use it](#how-to-use-it)
 - [License](#license-information)

In English "skedaddle" is verb meaning "to run off hastily."  `asteroid-skedaddle` is an outdoor exercise log application that runs on [AsteroidOS](https://asteroidos.org/).  Although initially concieved and developed as a running app, it can be used to track other outdoor exercise, such as bicycle rides, hiking, skiing, etc.  In short, any outdoor activity (so that satellite location services can be used) and that has you moving to different locations over time could be logged.  As such, when this descriptions uses "run", it can be construed to mean any of these kinds of activities, although currently there is no mechanism within the app to distinguish different activities.

![screenshot](https://github.com/beroset/asteroid-skedaddle/raw/main/screenshot.jpg?raw=true, "screen shot")

## Features

 * Preserves your privacy - no data is uploaded anywhere, ever.  Your data is yours.
 * Logs the exercise in [GPX format](https://www.topografix.com/gpx.asp)
 * Measures, displays and stores heartrate
 * Uses satellite global positioning on the watch for location
 * Shows number of satellites and currently used satellites for positioning
 * Shows total distance and elapsed time during your exercise
 * Keeps recording with the display off, or with the application closed
 * Spoken updates every half kilometer tells you distance, total time and current pace
 * Multiple languages support
 * Waypoint logging

## How to use it
If you're going out for a run (or some other outdoor exercise), you can use this application on your watch to both time/track the run and also to get spoken updates up to every half kilometer.  

### Set up
The first thing to do is to configure the application.  It will remember your preferences, so you need only do this once (or as often as your preference changes).  Tap the "gear" button on the right side of the main screen to enter configuration.  It has two controls:  at the top is a control to set spoken updates, and at the bottom is a control to use miles (or the default, which is kilometers).  They interact, so if you are using kilometers, the speech control will list "off", "half kilometer", and "kilometer" as the three selectable spoken update frequencies.  If you have chosen to use miles, your choices are "off", "half mile" and "mile".  After selecting your chosen preferences, you can swipe right to return to the main screen.

### Wait for satellites
Without location information, the application can't tell how far you have run, so it is little more than a stopwatch without that.  For this reason, you may want to wait a moment to let the watch acquire the location satellites needed to track your distance.  The main screen has two numbers under "sats" that report how many satellites are "seen" by the watch and how many are in use to determine location.  Geosynchronous satellites are very far away (22,500 km) and the watch's antenna is small, so it often needs a bit of time to acquire the satellite signals.  Accurate positioning requires at least 3 satellites, so the "sats" numbers are color coded.  They are red (really light pink) if the number of satellites used is 0, light yellow if the number of satellites used is 1, 2, or 3, and light green if the number of satellites is 4 or more.  The more satellites used the better the accuracy.  Due to the way satellite positioning works, it can take up 12 minutes for the watch to get a location, so leave a little extra time before your run.  Also, depending on your location (e.g. dense urban vs. flat fields) and whether you're outdoors or indoors (and if you're inside, the construction of the building you're in) the very weak satellite signals are even harder for the watch to receive, so accuracy may suffer.

To make it easier to know when the app has acquired satellites, it down reports "satellites acquired" by voice once the numbers turn green *and* this has been the state for at least three consecutive seconds.

### Go run!
Once your watch shows the number of "used" satellites in green, you can start your run.  Do this by pressing the "play" button (triangle icon) on the left side of the screen.  As you run, the distance at the top of the screen and the time at the bottom of the screen will track your progress.  In the middle right, between "used" and the gear icon, the current local time is displayed.  The display turns off as usual to save power, and AsteroidOS closes the application shortly after that, but the recording carries on in the background, including the spoken updates.  To see how you are doing, or to stop the run, just open the application again.

### Waypoints
If, during your run, you'd like to mark a location as a waypoint, hold down the flag icon at the bottom of the screen.  The flag will briefly turn green, signfying that it has logged the waypoint.

### Cool down
After your run, open the application if needed and hit the "pause" button, which is in the same location on the screen as the "play" button was before you started.  Your distance and time will stop updating.  The other thing that happens is that the recording of your run will be saved as a file on your watch under the `/home/ceres/runlogs` directory with a name like `runlog2025-03-20_14-34-42.gpx`.  The `runlog` at the beginning of the file name and the `.gpx` at the end are fixed and unchanging, but the part in the middle is the date and time in local time. (You *do* have your watch set to the correct timezone, don't you?)  You can move this file from your watch to a computer for further analysis if you like.  The file is in standard [GPX format](https://www.topografix.com/gpx.asp), so one convenient way of plotting your running route from your computer is to use a tool like [GPXSee](https://www.gpxsee.org/) or [GPX studio](https://gpx.studio/).

### Some technical notes
Location data accuracy is largely a function of the watch hardware and how many satellites are being used to track.  I have done some testing by using my phone and watch simultaneously to track a few runs.  Unsurprisingly, the accuracy is much higher on the phone but that is for several reasons:
 1. phones use their cellular communications to both download satellite location data and to get an initial fix on location
 2. some phones use local tower identifications or WiFi hotspot mapping to augment location data
 3. some phones use inertial sensors (gyroscopes and accelerometers) to further augment location data

If you use this app and run often, to avoid filling all of the space on your watch, you will need to occasionally delete files from the watch.  There is currently no provision to do this through the app.

### How recording works
There are two programs.  `asteroid-skedaddle` is the user interface.  `skedaddled` is a systemd user service that owns the GPS, the heart rate sensor, the log file and the voice.  D-Bus starts it when the application opens, and it exits by itself 30 seconds after there is nothing left for it to do.

While it is recording, `skedaddled` holds a CPU keepalive session with MCE, so the display can be off but the watch does not suspend.  It does the same while looking for satellites before a run, but gives up 15 minutes after the display goes off.  After a run, everything is turned off as soon as the display goes off or the application is closed.

The interface is `org.asteroid.Skedaddle` on the session bus.  At the end of each run, a summary is written to the journal, which you can see with `journalctl --user -u skedaddled`:

    Recorded 1799 points in 1800.4 s, longest gap 2.0 s, suspended for 0.0 s

To find out what the GPS of a particular watch does when the watch *is* allowed to suspend, run the service with `--no-keepalive` and compare the summaries.  Do this with the watch off its charger.

The recorder can also be built and run on an ordinary Linux computer, using a file of NMEA sentences instead of a GPS:

    cmake -S . -B build -DDAEMON_ONLY=ON && cmake --build build
    build/daemon/skedaddled --nmea track.nmea

## License Information

asteroid-skedaddle is released under the [GPL version 3](LICENSE) license.
