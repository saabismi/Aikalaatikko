// The multiplayer server of Aikalaatikko, for Linux. It passes on where each
// player is and what they write, and stores nothing.
//
//     server [port] [largest number of players]

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>

#include "../Historyviewer/protocol.h"

using namespace protocol;

namespace {

const std::size_t WAITING_LIMIT = 256 * 1024; // Unsent bytes of one player.
const int HELLO_SECONDS = 10;
const int SILENT_SECONDS = 60; // Loading the city can take a while.
const int CHAT_BURST = 5;      // Messages in CHAT_SECONDS.
const int CHAT_SECONDS = 5;

struct Client {
    int socket;
    std::string received;
    std::string waiting; // Not yet sent.
    unsigned int number; // 0 until the player has joined.
    std::string name;
    unsigned char colour[3];
    std::time_t heard;
    std::time_t chatStart;
    int chatCount;
    bool drop;    // Close when the waiting bytes have been sent.
    bool gone;    // Close now.

    explicit Client(int s)
        : socket(s), number(0), heard(std::time(0)), chatStart(0),
          chatCount(0), drop(false), gone(false) {}
};

std::vector<Client*> clients;
unsigned int maximumPlayers = 16;
unsigned int nextNumber = 1;

void send(Client& client, const std::string& message) {
    client.waiting += message;
    if (client.waiting.size() > WAITING_LIMIT)
        client.gone = true;
}

void sendToPlayers(const std::string& message, const Client* except) {
    for (std::size_t i = 0; i < clients.size(); ++i) {
        if (clients[i] != except && clients[i]->number && !clients[i]->gone)
            send(*clients[i], message);
    }
}

// Lower case for comparing names, also of letters such as A and O with dots.
std::string lower(std::string text) {
    for (std::size_t i = 0; i < text.size(); ++i) {
        const unsigned char c = text[i];
        if (c >= 'A' && c <= 'Z') {
            text[i] = (char)(c + 32);
        } else if (c == 0xC3 && i + 1 < text.size()) {
            const unsigned char d = text[++i];
            if (d >= 0x80 && d <= 0x9E && d != 0x97)
                text[i] = (char)(d + 32);
        }
    }
    return text;
}

std::string joinMessage(const Client& client) {
    Writer join(JOIN);
    join.word(client.number);
    for (int i = 0; i < 3; ++i)
        join.byte(client.colour[i]);
    join.shortText(client.name);
    return join.finish();
}

void reject(Client& client, Reason reason) {
    Writer message(REJECT);
    message.byte(reason);
    send(client, message.finish());
    client.drop = true;
}

// Messages are handled one at a time, so of two players who ask for the same
// name at the same moment, one is always first.
void hello(Client& client, Reader& in) {
    const unsigned long magic = in.number();
    const unsigned int version = in.word();
    for (int i = 0; i < 3; ++i)
        client.colour[i] = (unsigned char)in.byte();
    const std::string name = in.shortText();

    if (!in.ok() || magic != MAGIC) {
        client.gone = true;
        return;
    }
    if (version != VERSION) {
        reject(client, OLD_VERSION);
        return;
    }
    const int length = characters(name);
    if (length < 1 || length > (int)MAXIMUM_NAME
        || name[0] == ' ' || name[name.size() - 1] == ' ') {
        reject(client, BAD_NAME);
        return;
    }

    unsigned int players = 0;
    for (std::size_t i = 0; i < clients.size(); ++i) {
        if (!clients[i]->number || clients[i]->gone)
            continue;
        ++players;
        if (lower(clients[i]->name) == lower(name)) {
            reject(client, NAME_TAKEN);
            return;
        }
    }
    if (players >= maximumPlayers) {
        reject(client, FULL);
        return;
    }

    client.name = name;
    client.number = nextNumber;
    nextNumber = nextNumber % 65535 + 1;

    Writer welcome(WELCOME);
    welcome.word(client.number);
    send(client, welcome.finish());

    for (std::size_t i = 0; i < clients.size(); ++i) {
        if (clients[i] != &client && clients[i]->number && !clients[i]->gone)
            send(client, joinMessage(*clients[i]));
    }
    sendToPlayers(joinMessage(client), &client);
    std::printf("%s joined (%u/%u)\n",
        name.c_str(), players + 1, maximumPlayers);
}

void say(Client& client, Reader& in) {
    const std::string text = in.longText();
    const int length = characters(text);
    if (!in.ok() || length < 1 || length > (int)MAXIMUM_CHAT)
        return;

    const std::time_t now = std::time(0);
    if (now - client.chatStart >= CHAT_SECONDS) {
        client.chatStart = now;
        client.chatCount = 0;
    }
    if (++client.chatCount > CHAT_BURST)
        return;

    Writer message(CHAT);
    message.number((unsigned long)now);
    for (int i = 0; i < 3; ++i)
        message.byte(client.colour[i]);
    message.shortText(client.name);
    message.longText(text);
    sendToPlayers(message.finish(), 0);
}

void handle(Client& client, const std::string& message) {
    const unsigned int type = (unsigned char)message[0];
    Reader in(message.data() + 1, message.size() - 1);

    if (!client.number) {
        if (type == HELLO)
            hello(client, in);
        else
            client.gone = true;
        return;
    }

    if (type == STATE) {
        const State state = in.state();
        if (!in.ok())
            return;
        Writer player(PLAYER);
        player.word(client.number);
        player.state(state);
        sendToPlayers(player.finish(), &client);
    } else if (type == SAY) {
        say(client, in);
    }
}

void receive(Client& client) {
    char buffer[4096];
    const ssize_t length = recv(client.socket, buffer, sizeof(buffer), 0);
    if (length == 0
        || (length < 0 && errno != EAGAIN && errno != EWOULDBLOCK
            && errno != EINTR)) {
        client.gone = true;
        return;
    }
    if (length < 0 || client.drop)
        return;

    client.received.append(buffer, (std::size_t)length);
    client.heard = std::time(0);

    std::string message;
    while (!client.gone && !client.drop) {
        const int result = take(client.received, message);
        if (result == 0)
            break;
        if (result < 0)
            client.gone = true;
        else
            handle(client, message);
    }
}

void flush(Client& client) {
    if (!client.waiting.empty()) {
        const ssize_t length = ::send(
            client.socket, client.waiting.data(), client.waiting.size(), 0
        );
        if (length > 0)
            client.waiting.erase(0, (std::size_t)length);
        else if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)
            client.gone = true;
    }
    if (client.drop && client.waiting.empty())
        client.gone = true;
}

void removeGone() {
    for (std::size_t i = 0; i < clients.size();) {
        Client* client = clients[i];
        if (!client->gone) {
            ++i;
            continue;
        }
        close(client->socket);
        clients.erase(clients.begin() + i);
        if (client->number) {
            Writer leave(LEAVE);
            leave.word(client->number);
            sendToPlayers(leave.finish(), 0);
            std::printf("%s left\n", client->name.c_str());
            i = 0; // Sending may have dropped others.
        }
        delete client;
    }
}

} // namespace

int main(int argc, char** argv) {
    const unsigned int port =
        argc > 1 ? (unsigned int)std::atoi(argv[1]) : DEFAULT_PORT;
    if (argc > 2)
        maximumPlayers = (unsigned int)std::atoi(argv[2]);
    if (port == 0 || port > 65535 || maximumPlayers == 0
        || maximumPlayers > 250) {
        std::fprintf(stderr, "Usage: %s [port] [players, 1-250]\n", argv[0]);
        return 1;
    }

    std::signal(SIGPIPE, SIG_IGN);
    setvbuf(stdout, 0, _IOLBF, 0);

    const int listener = socket(AF_INET, SOCK_STREAM, 0);
    const int on = 1;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));

    sockaddr_in address;
    std::memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons((unsigned short)port);

    if (listener < 0
        || bind(listener, (sockaddr*)&address, sizeof(address)) != 0
        || listen(listener, 8) != 0) {
        std::perror("Cannot listen");
        return 1;
    }
    std::printf("Listening on port %u for %u players\n",
        port, maximumPlayers);

    for (;;) {
        std::vector<pollfd> waits(clients.size() + 1);
        waits[0].fd = listener;
        waits[0].events = POLLIN;
        for (std::size_t i = 0; i < clients.size(); ++i) {
            waits[i + 1].fd = clients[i]->socket;
            waits[i + 1].events =
                (short)(POLLIN | (clients[i]->waiting.empty() ? 0 : POLLOUT));
        }

        if (poll(&waits[0], waits.size(), 1000) < 0 && errno != EINTR) {
            std::perror("poll");
            return 1;
        }

        const std::size_t count = clients.size();
        for (std::size_t i = 0; i < count; ++i) {
            if (waits[i + 1].revents & (POLLIN | POLLHUP | POLLERR))
                receive(*clients[i]);
        }

        if (waits[0].revents & POLLIN) {
            const int accepted = accept(listener, 0, 0);
            if (accepted >= 0) {
                // A few places beyond the players, to answer "full".
                if (clients.size() >= maximumPlayers + 8) {
                    close(accepted);
                } else {
                    fcntl(accepted, F_SETFL, O_NONBLOCK);
                    setsockopt(accepted, IPPROTO_TCP, TCP_NODELAY,
                        &on, sizeof(on));
                    clients.push_back(new Client(accepted));
                }
            }
        }

        const std::time_t now = std::time(0);
        for (std::size_t i = 0; i < clients.size(); ++i) {
            Client& client = *clients[i];
            const int limit = client.number ? SILENT_SECONDS : HELLO_SECONDS;
            if (now - client.heard > limit)
                client.gone = true;
            if (!client.gone)
                flush(client);
        }
        removeGone();
    }
}
