# Multiplayer server

A small program for Linux (tested with GCC, meant for Debian 12). It needs no libraries. It passes on where each player is and what they write in the chat. Nothing is saved, and chat messages are not logged.

This folder has everything the server needs. `protocol.h` is a copy of `Historyviewer/protocol.h`: building the program in Code::Blocks updates it. Don't edit the copy.

## Install on Debian 12

Copy this folder to the server. Then, in the folder:

```
sudo apt install g++
g++ -O2 -std=c++98 -Wall server.cpp -o server
sudo install -D server /opt/aikalaatikko/server
sudo cp aikalaatikko.service /etc/systemd/system/
sudo systemctl enable --now aikalaatikko
```

Only the commands with `sudo` need it. The service itself runs as a temporary user without rights, so don't start `./server` by hand with `sudo`.

The port is TCP 28200. Open it in the firewall if there is one. The port and the largest number of players (16) are the two numbers in `aikalaatikko.service`.

## Update the server

Needed when `server.cpp`, `protocol.h` or `aikalaatikko.service` has changed.

1. Build the program in Code::Blocks first, so that `protocol.h` here is up to date.
2. Copy this folder to the server, over the old copy.
3. In the folder:

```
g++ -O2 -std=c++98 -Wall server.cpp -o server
sudo install -D server /opt/aikalaatikko/server
sudo systemctl restart aikalaatikko
```

The restart drops everyone who is connected.

If `aikalaatikko.service` changed, also run this before the restart. It replaces your own changes to the port or the number of players:

```
sudo cp aikalaatikko.service /etc/systemd/system/
sudo systemctl daemon-reload
```

## Check that it runs

```
systemctl status aikalaatikko
sudo journalctl -u aikalaatikko -n 50
```

The log shows who joined and left.

## Good to know

- There is no password, and the traffic is not encrypted. Anyone who knows the address can join under any free name.
- A new version of the server or the program may change the messages. Then both have to be updated, and an old program is told so.
