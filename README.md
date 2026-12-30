# Aikalaatikko

A simple program for roaming a historical city model, alone or with others: fly over it or drive around in it. It is made for old computers: C++98, the Win32 API and OpenGL 1.1, for 32-bit Windows XP and later. The viewer in it is called Historyviewer.

- [User guide](docs/historyviewer-user-guide.md): controls, driving, graphics settings, `car.ini` and `settings.ini`, adding the city data
- [Developer guide](docs/historyviewer-developer-guide.md): building the program, how it works inside, file formats
- [Multiplayer server](aikalaatikko-server/README.md): installing and updating it on Linux
- [Issues and plans](issues-plans.md)

The city data is not in this repository. It is made from the tiles of wallroofer, roader and landcoverer with `convert_wallroofer_tiles.py`, or with the scripts of [historical_city_model](https://github.com/saabismi/historical_city_model), where Historyviewer was first developed.

## AI disclaimer

The code is mainly made with AI tools (GPT, Claude) with some manual edits. The idea of the project is completely human-made.
