# Historyviewer issues and plans

Updated 2026-12-31 15:52 (Helsinki time)

This is the to-do list for Historyviewer. Branch names below are from the historical_city_model repository, where it was developed until 2026-12-30.

- **Issues** get fixed when work is being done on Historyviewer anyway.
- **Plans** are started only on a specific command. Threads are free to ask whether a plan should be done.

## Issues

| # | Issue | Status |
|---|---|---|
| H1 | Capture the mouse at start, release it in the Esc menu | Fixed 2026-12-30 (branch pr-9-controls-and-settings) |
| H2 | WASD and Q/E keep working while the Esc menu is open (camera and car) | Fixed 2026-12-30 (branch pr-9-controls-and-settings) |
| H3 | Settings panel should be slightly transparent | Fixed 2026-12-30 (branch pr-9-controls-and-settings) |
| H4 | Rename "Exit to Windows: button" to use Home, and make Home close the program | Fixed 2026-12-30 (branch pr-9-controls-and-settings) |
| H5 | Save settings to a file, load them, and add a "Custom settings" preset to the launcher | Fixed 2026-12-30 (branch pr-9-controls-and-settings) |
| H6 | Remove the world view and its Home keybind | Fixed 2026-12-30 (branch pr-9-controls-and-settings) |
| H7 | Flickering (z-fighting) when zoomed far out | Fixed 2026-12-30 (branch pr-10-depth-precision) |
| H8 | Use the Tapiola 2000 logo, and title the window "Historyviewer - Tapiola 2000" | Fixed 2026-12-30 (branch pr-9-controls-and-settings) |
| H9 | Car settings in an editable file | Fixed 2026-12-30 (branch pr-8-car-settings) |
| H10 | Car steering must not get weaker at speed (also in Godot) | Fixed 2026-12-30 (branches pr-8-car-settings and pr-12-steering-and-icon); Godot: branch car-full-steering in tapio-ota-viewer |
| H11 | Keep Windows 98 compatibility | Open: the build made with a new compiler very likely does not start on Windows 98 |
| H12 | Billboard tree textures lose the trunk over one vertical band; the thinnest trees are worst | Open |

## Plans

| # | Plan | Status |
|---|---|---|
| HP1 | Street lights, when street lights are implemented in roader | Waits for roader |
| HP2 | Simple multiplayer with a C++ server | Done 2026-12-31 (branch multiplayer) |
| HP3 | Chat | Done 2026-12-31 (branch multiplayer) |
| HP4 | World clock and lighting | Not started |
| HP5 | Map and minimap | Not started |
| HP6 | Settings menu with tabs | Done 2026-12-31 (branch multiplayer) |
| HP7 | Handbrake, later headlights | Handbrake done 2026-12-31 (branch multiplayer) |
| HP8 | Linux client that joins the same multiplayer | On hold until Samuli says |
| HP9 | "Connection lost" message on screen | Not started |
| HP10 | Multiplayer tab in the settings, to rejoin | Not started |
| HP11 | New tile names and the area file of wallroofer, roader and landcoverer | Done 2026-12-31 (branch tile-names) |

Order wanted: HP2, HP3, then separately and later HP1 and HP5.

## Issue details

### H1: Mouse capture
The mouse should be captured when the program starts, so that the camera can be moved without holding the left or right mouse button. Opening the Esc menu releases the mouse.

### H2: Movement keys in the Esc menu
While the Esc menu is open, the WASD controls of both the car and the camera should work, Q and E too. There should be no other camera controls (the mouse does not turn the camera).

### H3: Transparent settings panel
The settings panel should have a slightly transparent background.

### H4: Exit with Home
In the Esc menu, change the "button" part of "Exit to windows: button" to "Home", and make the Home key close the program and exit to Windows. Home is free once H6 is done.

### H5: Saved custom settings
Add an Esc menu entry "Save settings to file", which saves the settings to a file (for example settings.file, in whatever file type suits best), and an option to load them from the file. Add a new preset "Custom settings" to the launcher, which loads the settings from that file. Custom settings are NOT saved automatically when the program closes, only when the user chooses to save. By default the file doesn't exist, and the launcher shows something like "no settings file found" in its slot.

### H6: Remove the world view
The world view and its Home keybind are removed.

### H7: Flickering when zoomed far out
When zoomed very far, the world flickers and z-fights; closer in it can't be noticed. It is not known whether this is expected. Claude's guess, not checked in the code: the depth buffer loses precision at long range, so roads and ground that are close in height fight each other. Moving the near plane out as the camera zooms out, or a depth offset for roads, would be the first things to try.
Screenshot: H_historyviewer_zfight.png in the project files (generator-issues).

### H8: Logo and title
Historyviewer should use the same Tapiola 2000 logo as the Godot project. The title bar should read "Historyviewer - Tapiola 2000". "Tapiola 2000" must come from a field that defines the program name, not from a hardcoded value.

### H9: Editable car settings
The car's parameters should be in an editable file, for example the maximum steering angle and acceleration: the same things that are editable in Godot.

### H10: Steering at speed
In both Godot and Historyviewer, the maximum steering angle must not get smaller as the speed rises. Now it is annoying to drive fast, because the car arbitrarily doesn't steer properly.

Refined by Samuli the same day: the full angle must be reachable at speed too, but the wheels should turn towards it slower than at low speed.

### H11: Windows 98
Windows 98 compatibility is wanted, although it has not been tried on real hardware yet. The current build (MinGW with GCC 13) imports functions that the msvcrt.dll of Windows 98 very likely lacks, such as `_strtoui64`. Building with the older compiler of Code::Blocks 10.05 is the first thing to try. New code must use only what Windows 98 has.

## Plan details

### HP1: Street lights
Historyviewer should get street lights when they are implemented in roader (plan P2 in the wallroofer repository's issues-plans.md).

### HP2: Multiplayer
Singleplayer stays. The start window gets a choice between singleplayer and multiplayer. A server on Linux (Debian 12), preferably C++, receives each player's own data and hands out the others'. To share: nickname, player position, time (Unix time?), car position, angle, speed, and perhaps the wheel angle. A player should be unique, maybe not only by name. If two try to join with the same name at the same moment, one is first and the other gets the error "name taken".

### HP3: Chat
Messages go through the server, which passes them to everyone. Nothing is stored. Shown: nickname, time and text. Perhaps a length limit. The Y key opens the chat. The background is see-through, and the chat disappears after a while without new messages.

### HP4: World clock and lighting
The server sends the world's time of day to everyone. It changes the lighting, and in the dark the street lights come on. A player can set the time; the first command wins, and perhaps the clock can't be changed again within 10 seconds.

### HP5: Map and minimap
Sources: orthophoto 2001, orthophoto 2026, a street guide map from the 1990s. The minimap shows the guide map, or a ready-made picture of the game world with roads and buildings. In multiplayer the map shows the other players and their nicknames.

### HP6: Settings tabs
The settings are getting confusing. Tabs, for example Graphics, Saving/loading and Car settings.

### HP7: Handbrake
A handbrake that allows handbrake turns. The car is front-wheel drive, so this is not real power drifting. Headlights later, when there are street lights.

### HP8: Linux client
A Linux version of the program that joins the same multiplayer as the Windows ones. The network messages must therefore be the same on every system.

### HP9: Connection lost message
If the connection to the server is lost (the client goes offline, the server stops, or anything else), the player keeps roaming undisturbed, since the world is local. A red text "connection lost" on a grey see-through background is shown in the top right corner. The chat line that says so today stays, because it is easier to notice; the red text comes in addition to it. A dropped cable or Wi-Fi can go unnoticed for a long time, so this probably needs a regular "still here" message from the server, and then a server update.

### HP10: Multiplayer tab
The settings get a tab "Multiplayer", where the player can rejoin without restarting the program. Today connecting waits up to 5 seconds and the program stands still meanwhile, which should be looked at when this is done.

### H12: Billboard trunk missing over one band
On some billboard tree textures the trunk disappears over one portion of its height, not at one distance. The gap is a band across the trunk, and the thinnest trees are affected most. Reported by Samuli 2026-12-31 15:49 and 15:50 UTC.
Claude's guess, not checked: the trunk is drawn very thin in the texture, so one row of it gets alpha 0 (or is cut away by a threshold, or a rounding step in the generator skips it). To check: which generator makes the billboards (the converter in this repo, or landcoverer's texture tools, tools/make_textures.py, in the wallroofer repo), and how it draws and cuts trunks below a minimum width.
