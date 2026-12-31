# Historyviewer user guide

Historyviewer shows a historical city model that you can fly and drive around in. It is a small Windows program made for old computers: it needs OpenGL 1.1 and is built for 32-bit Windows XP and later. It has been run on a Windows XP laptop from 2005, where the Medium preset is usable.

If you want to change the program itself, see the [developer guide](historyviewer-developer-guide.md).

## Starting

1. Start `Historyviewer.exe` (in `Historyviewer\bin\Release`).
2. Choose a graphics preset. On an old computer start with **Low** or **Very low**. You can also choose full screen and its resolution here.
3. You start in the air over the middle of the city. The tiles nearest to you load first.

The program finds the city data by itself, if the data folder is next to the program or in one of the three folders above it. To open another data folder, drop the folder on `Historyviewer.exe`.

## Controls

The mouse always turns the view, so you don't need to hold a button. Open the settings with Esc to get the mouse pointer back. Switching to another program with Alt+Tab frees it too.

| Key | What it does |
|---|---|
| W, A, S, D | Move |
| Q, E | Down, up |
| Shift | Move four times faster |
| Mouse wheel | Flight: speed. Orbit: zoom. Car: distance to the car |
| Tab | Change between flight and orbit |
| Right button + mouse | Orbit: move sideways |
| C | Get in the car, or out of it |
| Space | In the car: handbrake |
| Y | In multiplayer: write a chat message |
| Esc | Open and close the settings |
| Home | Close the program |
| F1 | Hide or show the help text |
| F2 | Wireframe |
| F3, F4, F6 | Hide or show plants, buildings, roads |
| F5 | Go to the first tile that has buildings |

In orbit mode the camera turns around the orange cross.

## Multiplayer

In the start window choose **Multiplayer**, write a name and the address of the server, pick the colour of your name tag and then a graphics preset. The choices are remembered in `multiplayer.ini` next to the program. Without a server, or with **Singleplayer**, everything works as before.

- The others are shown as cars when they drive and as diamonds when they fly, with their names above them.
- A name can be up to 20 characters and only one player at a time can have it.
- In multiplayer the paint of your car has the colour of your name tag. In singleplayer it has the car's own colour.
- There are no collisions: you can drive through each other.
- Everyone needs their own copy of the city data. Players see each other in the right places even if their data was converted separately.
- If the connection is lost, the program goes on alone. Start it again to rejoin.

**Chat:** press **Y**, write and press Enter. Esc cancels. While you write, the keys do not move you. The chat goes away 10 seconds after the last message, and it is not saved anywhere. A message can be 200 characters long.

## Driving

C puts the car on the ground below you (in orbit mode at the orange cross) and gets you in. W accelerates, S brakes and then reverses, A and D steer, and Space is the handbrake. C gets you out, and the camera stays where it is. There is no suspension and there are no collisions, so you can drive through walls.

If C does nothing, the data folder has no car. [Adding the city data](#adding-the-city-data) tells how to add it.

### Changing how the car drives

The program makes `car.ini` next to `Historyviewer.exe` the first time it starts. Open it in Notepad, change a number and save. The file is read every time you get in, so press C twice to try the change.

The same values are in the settings, on the tab **Car and saving**. A change there is used at once. "Save settings to file" writes it to `car.ini`, and "Load settings from file" forgets changes that were not saved.

| Name | Usual value | Meaning |
|---|---|---|
| `max_speed_kmh` | 120 | Top speed, km/h |
| `max_reverse_kmh` | 20 | Top speed in reverse, km/h |
| `acceleration` | 3.0 | From standstill, m/s². It fades towards the top speed. 3.0 gives 0–100 km/h in about 13 s |
| `braking` | 8.0 | m/s² |
| `coasting` | 0.8 | Slowing down with no key pressed, m/s² |
| `max_steer_degrees` | 35 | Largest angle of the front wheels, the same at every speed |
| `steer_rate` | 70 | How fast the front wheels turn when the car stands still, degrees per second |
| `steer_half_speed_kmh` | 40 | The wheels turn slower the faster you drive: half as fast at this speed. They straighten equally fast at every speed |
| `mouse_sensitivity` | 0.003 | Turning of the camera in the car, radians per pixel |
| `camera_distance` | 7.0 | Distance from the car when you get in, m |
| `min_distance`, `max_distance` | 3.0, 60.0 | Limits of the mouse wheel, m |

**Handbrake.** While Space is held, the rear of the car loses its grip: the nose turns faster and the car slides on where it was going. The car is front-wheel drive, so holding W pulls it straight. The values are under `[Handbrake]` in `car.ini`:

| Name | Usual value | Meaning |
|---|---|---|
| `braking` | 3.0 | Slowing down while Space is held, m/s² |
| `turning` | 1.6 | How many times faster the nose turns |
| `max_spin_degrees` | 130 | The fastest the nose turns, degrees per second |
| `grip` | 0.8 | How fast the car starts to go where it points while Space is held. Smaller slides wider |
| `grip_after` | 3.0 | The same after letting go |
| `throttle_pull` | 1.5 | Added grip while W is held |
| `slide_braking` | 5.0 | Slowing down when going sideways, m/s² |
| `max_slide_degrees` | 80 | The most the car can point away from where it goes |

If the steering is too quick at speed, lower `steer_half_speed_kmh`. If it is too slow, raise it. Delete the file to get the usual values back.

## Graphics settings

Esc opens the settings. They have three tabs:

- **Graphics**: the preset and how things look.
- **Distance and speed**: how far things are drawn and loaded, and the screen.
- **Car and saving**: saving and loading, exit, and how the car drives.

Click a tab, or move Up to the row of tabs and press Left or Right. Up and Down select a row, Left and Right change it, and the mouse works too: left button for more, right button for less. You can keep moving with WASD, Q and E while the settings are open, to see what a change does. Rows marked "at the next start" change only when the program starts again.

| Setting | If the program is slow |
|---|---|
| View distance | The most useful one to lower. Load radius and Unload radius follow it upwards |
| Cache | Memory for the city. If it fills up, the far tiles are missing. Raise it if you have memory, lower it if Windows starts to use the hard disk |
| Buildings, Roads, Vegetation up to | Part of the view distance where they are drawn |
| Small parts up to | Window frames, drainpipes, road markings and so on. Lower it |
| Terrain detail | Lower it |
| Vegetation cards, LOD floor, density | Fewer cards, a higher floor and a larger N are faster |
| Texture size, compression | Smaller and compressed textures need less graphics memory |
| Texture filter | "simple" is the fastest |
| Lighting, Fog, Sky, Ground | Small effect on newer cards, larger on very old ones |
| Frame rate limit, Vertical sync | Turning both off shows how fast the computer is |

### Saving your own settings

Changes are **not** saved by themselves. Choose "Save settings to file" in the settings. That makes `settings.ini` next to the program, and the start window then has the button "Custom settings", which uses it. "Load settings from file" takes the saved settings back into use while the program runs.

`settings.ini` is plain text. The line above every value tells what can be written there. Delete the file to get rid of the saved settings. If the program's folder can't be written to, for example on a CD, the file goes to your application data folder (`%APPDATA%\Historyviewer settings.ini`).

## Adding the city data

The data is made from the tiles of wallroofer, roader and landcoverer, the same ones that the Godot viewer tapio-ota-viewer uses. You need Python 3 and `pip install numpy scipy pillow`. In the main folder of this repository, run:

`python convert_wallroofer_tiles.py C:\path\to\tapio-ota-viewer`

The result goes to `Historyviewer\tapiola2000`, where the program finds it. The tiles of the three programs must have been made with the same area file. If you converted tiles with other names before (`-8_8` instead of `3792_66738`), empty the folder first, because the old files are not removed. To only add the car to data that was converted earlier, add `--car-only` to the command.

**Your own models.** Models that you have added to wallroofer are in its tiles folder: `models.json` and the folder `models`. Copy both to `tiles_wallroofer` with the tiles. The converter puts each model into the buildings of the tile where its middle is, in place of the generated buildings under it, so it is shown at every distance where buildings are shown. Its small parts are left out far away, as in other buildings. If you change a model or its place, convert again.

### A different car

The car comes from the Godot viewer. For another one, give the converter these, together with `--car-only` if the rest of the data is ready:

| Option | Usual value | Meaning |
|---|---|---|
| `--car-model` | `models/VasaPB3_SF.glb` | The model, a path from the folder of tapio-ota-viewer |
| `--car-wheel` | `Stål` | Part of the names of the four wheels |
| `--car-paint` | `Kaross` | Part of the name of the paint material, which takes the colour of the player |
| `--car-scale` | 0.54 | Size of the model |

If no material has that name, the car keeps its own colours. A data folder made before this has to get its car again with `--car-only` to be painted.

## Name and logo

The name in the title bar and the logo are built into the program, so the `.exe` works alone in any folder. To change them, put a file `program.ini` next to the program:

```
[Program]
name = Tapiola 2000
logo = logo\tapiola2000.ico
```

The program looks for the file next to itself and in the three folders above it. The place of the logo is relative to `program.ini`, and the logo is an icon file. `python make_logo_icon.py picture.png` makes one from a picture.

## Problems

- **"Cannot read terrain_index.txt":** the data folder was not found. Put it in the `Historyviewer` folder or drop it on the program.
- **Parts of the city are missing far away:** the cache is full. Raise "Cache", or lower "View distance".
- **The city looks grey far away:** that is fog, which hides the edge of the view. It can be turned off.
