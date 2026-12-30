# Multiplayer server

A small program for Linux (tested with GCC, meant for Debian 12). It needs no libraries. It passes on where each player is and what they write in the chat. Nothing is saved, and chat messages are not logged.

## Install on Debian 12

Copy the whole repository, or the files `server/` and `Historyviewer/protocol.h` in the same folders, to the server. Then, in the `server` folder:

```
apt install g++
g++ -O2 -std=c++98 -Wall server.cpp -o server
install -D server /opt/aikalaatikko/server
cp aikalaatikko.service /etc/systemd/system/
systemctl enable --now aikalaatikko
```

The port is TCP 28200. Open it in the firewall if there is one. The port and the largest number of players (16) are the two numbers in `aikalaatikko.service`; after changing them run `systemctl daemon-reload` and `systemctl restart aikalaatikko`.

`journalctl -u aikalaatikko` shows who joined and left.

## Good to know

- There is no password, and the traffic is not encrypted. Anyone who knows the address can join under any free name.
- A new version of the server or the program may change the messages. Then both have to be updated, and an old program is told so.
