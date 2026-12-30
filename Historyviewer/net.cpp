#include "common.h" // Before anything that includes windows.h.
#include "net.h"
#include "protocol.h"

#include <winsock.h>
#include <mmsystem.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace net {
namespace {

const double PI = 3.14159265358979323846;
const unsigned long SEND_INTERVAL = 100;  // Milliseconds.
const double BEHIND = 150;  // Others are shown this much in the past.
const double GUESS = 1500;  // Longest time to move on without news.
const std::size_t LINES = 50;

SOCKET connection = INVALID_SOCKET;
bool started = false; // WSAStartup.
std::string received;
std::string waiting;
std::map<int, Player> others;
std::deque<Line> chat;
int ownNumber = 0;
unsigned long lastSent = 0;
unsigned long lastUpdate = 0;

void addLine(const Line& line) {
    chat.push_back(line);
    chat.back().added = timeGetTime();
    if (chat.size() > LINES)
        chat.pop_front();
}

void notice(const std::string& text) {
    Line line;
    line.time = std::time(0);
    line.notice = true;
    line.text = text;
    line.colour[0] = line.colour[1] = line.colour[2] = 0;
    addLine(line);
}

void closeSocket() {
    if (connection != INVALID_SOCKET)
        closesocket(connection);
    connection = INVALID_SOCKET;
    received.clear();
    waiting.clear();
    others.clear();
}

void lost() {
    closeSocket();
    notice("The connection to the server was lost.");
}

void flush() {
    while (connection != INVALID_SOCKET && !waiting.empty()) {
        const int length = send(
            connection, waiting.data(), (int)waiting.size(), 0
        );
        if (length > 0)
            waiting.erase(0, (std::size_t)length);
        else if (WSAGetLastError() == WSAEWOULDBLOCK)
            break;
        else
            lost();
    }
    // The server has stopped reading.
    if (waiting.size() > 65536)
        lost();
}

// Wait until the socket can be read or written. False after the deadline.
bool wait(bool writing, unsigned long deadline) {
    const long left = (long)(deadline - timeGetTime());
    if (left <= 0)
        return false;
    fd_set set, failed;
    FD_ZERO(&set);
    FD_SET(connection, &set);
    failed = set;
    timeval time;
    time.tv_sec = left / 1000;
    time.tv_usec = (left % 1000) * 1000;
    return select(
            0, writing ? 0 : &set, writing ? &set : 0, &failed, &time
        ) > 0
        && FD_ISSET(connection, &set);
}

// Read what has arrived. False when the server closed the connection.
bool receive() {
    char buffer[4096];
    for (int i = 0; i < 64; ++i) {
        const int length = recv(connection, buffer, sizeof(buffer), 0);
        if (length > 0)
            received.append(buffer, (std::size_t)length);
        else
            return length < 0 && WSAGetLastError() == WSAEWOULDBLOCK;
    }
    return true;
}

double wrapped(double angle) {
    return angle - 2 * PI * std::floor(angle / (2 * PI) + 0.5);
}

// a + (b - a) * share of every number, angles the short way round.
Pose mix(const Pose& a, const Pose& b, double share) {
    Pose p = b;
    p.east = a.east + (b.east - a.east) * share;
    p.north = a.north + (b.north - a.north) * share;
    p.up = a.up + (b.up - a.up) * share;
    p.yaw = a.yaw + wrapped(b.yaw - a.yaw) * share;
    p.pitch = a.pitch + (b.pitch - a.pitch) * share;
    p.roll = a.roll + (b.roll - a.roll) * share;
    p.speed = a.speed + (b.speed - a.speed) * share;
    p.steer = a.steer + (b.steer - a.steer) * share;
    return p;
}

// Where the samples put a player at our time "now".
Pose target(const Player& player, unsigned long now) {
    const std::deque<Sample>& s = player.samples;
    const double time =
        (double)(long)(now - player.firstHere) - player.delay - BEHIND;

    for (std::size_t i = s.size() - 1; i > 0; --i) {
        if (time < s[i - 1].time)
            continue;
        const Sample& a = s[i - 1];
        const Sample& b = s[i];
        const double length = b.time - a.time;
        if (a.pose.driving != b.pose.driving || length <= 0)
            return b.pose;
        double share = (time - a.time) / length;
        if (share <= 1)
            return mix(a.pose, b.pose, share);

        // Nothing newer has come: keep moving as before for a while.
        share = 1 + std::min(time - b.time, GUESS) / length;
        Pose guess = mix(a.pose, b.pose, share);
        guess.pitch = b.pose.pitch;
        guess.roll = b.pose.roll;
        guess.steer = b.pose.steer;
        guess.speed = time - b.time < GUESS ? b.pose.speed : 0;
        return guess;
    }
    return s.front().pose;
}

void addSample(Player& player, const protocol::State& state) {
    const unsigned long now = timeGetTime();
    if (player.samples.empty()) {
        player.firstTime = state.time;
        player.firstHere = now;
        player.delay = 0;
    }

    Sample sample;
    sample.time = (double)(long)(state.time - player.firstTime);
    sample.pose.driving = state.driving;
    sample.pose.east = state.east / 100.0;
    sample.pose.north = state.north / 100.0;
    sample.pose.up = state.up / 100.0;
    sample.pose.yaw = state.yaw / 10000.0;
    sample.pose.pitch = state.pitch / 10000.0;
    sample.pose.roll = state.roll / 10000.0;
    sample.pose.speed = state.speed / 100.0;
    sample.pose.steer = state.steer * PI / 180;

    if (!player.samples.empty()
        && sample.time <= player.samples.back().time) {
        return;
    }

    const bool shown = !player.samples.empty();
    Pose before = Pose();
    if (shown) {
        before = target(player, now);
        before.east += player.error.east;
        before.north += player.error.north;
        before.up += player.error.up;
        before.yaw += player.error.yaw;
    }

    // The quickest message so far tells how far the clocks are apart. It is
    // let grow slowly, in case one clock runs faster than the other.
    const double travel = (double)(long)(now - player.firstHere) - sample.time;
    player.delay = shown ? std::min(player.delay + 1, travel) : travel;

    player.samples.push_back(sample);
    if (player.samples.size() > 20)
        player.samples.pop_front();

    player.error = Pose();
    if (shown) {
        const Pose after = target(player, now);
        const double east = before.east - after.east;
        const double north = before.north - after.north;
        const double up = before.up - after.up;
        // A long way means a move, such as getting in a car elsewhere.
        if (east * east + north * north + up * up < 30 * 30) {
            player.error.east = east;
            player.error.north = north;
            player.error.up = up;
            player.error.yaw = wrapped(before.yaw - after.yaw);
        }
    }
}

void handle(const std::string& message) {
    using namespace protocol;
    const unsigned int type = (unsigned char)message[0];
    Reader in(message.data() + 1, message.size() - 1);

    if (type == JOIN) {
        const int number = (int)in.word();
        Player player = Player();
        for (int i = 0; i < 3; ++i)
            player.colour[i] = (unsigned char)in.byte();
        player.name = in.shortText();
        if (in.ok()) {
            others[number] = player;
            notice(player.name + " is here.");
        }
    } else if (type == LEAVE) {
        const int number = (int)in.word();
        std::map<int, Player>::iterator found = others.find(number);
        if (in.ok() && found != others.end()) {
            notice(found->second.name + " left.");
            others.erase(found);
        }
    } else if (type == PLAYER) {
        const int number = (int)in.word();
        const State state = in.state();
        std::map<int, Player>::iterator found = others.find(number);
        if (in.ok() && found != others.end())
            addSample(found->second, state);
    } else if (type == CHAT) {
        Line line;
        line.time = (std::time_t)in.number();
        line.notice = false;
        for (int i = 0; i < 3; ++i)
            line.colour[i] = (unsigned char)in.byte();
        line.name = in.shortText();
        line.text = in.longText();
        if (in.ok())
            addLine(line);
    }
}

// Handle the messages received so far. Stops after one of the given type.
bool handleReceived(std::string* wanted) {
    std::string message;
    int result;
    while ((result = protocol::take(received, message)) > 0) {
        const unsigned int type = (unsigned char)message[0];
        if (wanted && (type == protocol::WELCOME || type == protocol::REJECT)) {
            *wanted = message;
            return true;
        }
        handle(message);
    }
    return result == 0;
}

bool fail(const std::string& text, std::string& error) {
    closeSocket();
    error = text;
    return false;
}

} // namespace

bool connect(
    const std::string& host,
    const std::string& name,
    const unsigned char colour[3],
    std::string& error
) {
    closeSocket();
    chat.clear();

    if (!started) {
        WSADATA data;
        if (WSAStartup(MAKEWORD(1, 1), &data) != 0)
            return fail("Windows networking does not start.", error);
        started = true;
    }

    std::string machine = host;
    unsigned int port = protocol::DEFAULT_PORT;
    const std::size_t colon = machine.find(':');
    if (colon != std::string::npos) {
        port = (unsigned int)std::atoi(machine.c_str() + colon + 1);
        machine.erase(colon);
    }

    sockaddr_in address;
    ZeroMemory(&address, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons((u_short)port);
    address.sin_addr.s_addr = inet_addr(machine.c_str());
    if (address.sin_addr.s_addr == INADDR_NONE) {
        const hostent* found = gethostbyname(machine.c_str());
        if (!found)
            return fail("There is no server called " + machine + ".", error);
        CopyMemory(&address.sin_addr, found->h_addr_list[0], 4);
    }

    connection = socket(AF_INET, SOCK_STREAM, 0);
    if (connection == INVALID_SOCKET)
        return fail("Cannot open a connection.", error);

    u_long on = 1;
    BOOL noDelay = TRUE;
    ioctlsocket(connection, FIONBIO, &on);
    setsockopt(
        connection, IPPROTO_TCP, TCP_NODELAY,
        (const char*)&noDelay, sizeof(noDelay)
    );

    const unsigned long deadline = timeGetTime() + 5000;
    const std::string noAnswer = "The server " + host + " does not answer.";
    if (::connect(connection, (sockaddr*)&address, sizeof(address)) != 0
        && (WSAGetLastError() != WSAEWOULDBLOCK || !wait(true, deadline))) {
        return fail(noAnswer, error);
    }

    protocol::Writer hello(protocol::HELLO);
    hello.number(protocol::MAGIC);
    hello.word(protocol::VERSION);
    for (int i = 0; i < 3; ++i)
        hello.byte(colour[i]);
    hello.shortText(name);
    waiting = hello.finish();
    flush();

    std::string answer;
    while (answer.empty()) {
        if (connection == INVALID_SOCKET || !wait(false, deadline))
            return fail(noAnswer, error);
        const bool open = receive();
        if (!handleReceived(&answer) || (!open && answer.empty()))
            return fail(noAnswer, error);
    }

    protocol::Reader in(answer.data() + 1, answer.size() - 1);
    if ((unsigned char)answer[0] == protocol::REJECT) {
        const unsigned int reason = in.byte();
        return fail(
            reason == protocol::NAME_TAKEN ? "The name is taken."
            : reason == protocol::FULL ? "The server is full."
            : reason == protocol::OLD_VERSION
                ? "The server and this program are of different versions."
                : "The server does not accept this name.",
            error
        );
    }
    ownNumber = (int)in.word();
    lastSent = lastUpdate = timeGetTime();
    return true;
}

bool connected() {
    return connection != INVALID_SOCKET;
}

void disconnect() {
    closeSocket();
    if (started)
        WSACleanup();
    started = false;
}

void update(unsigned long now, const Pose& mine) {
    if (!connected())
        return;

    const bool open = receive();
    if (!handleReceived(0) || !open) {
        lost();
        return;
    }

    if (now - lastSent >= SEND_INTERVAL) {
        lastSent = now;
        protocol::State state;
        state.time = now;
        state.driving = mine.driving;
        state.east = (long)std::floor(mine.east * 100 + 0.5);
        state.north = (long)std::floor(mine.north * 100 + 0.5);
        state.up = (long)std::floor(mine.up * 100 + 0.5);
        state.yaw = (int)(wrapped(mine.yaw) * 10000);
        state.pitch = (int)(wrapped(mine.pitch) * 10000);
        state.roll = (int)(wrapped(mine.roll) * 10000);
        state.speed = (int)(
            std::max(-300.0, std::min(300.0, mine.speed)) * 100
        );
        state.steer = (int)(mine.steer * 180 / PI);

        protocol::Writer message(protocol::STATE);
        message.state(state);
        // An unsent place is out of date; do not pile them up.
        if (waiting.size() < 1024)
            waiting += message.finish();
    }
    flush();

    const double seconds = (now - lastUpdate) / 1000.0;
    lastUpdate = now;
    const double keep = std::exp(-6 * seconds);

    std::map<int, Player>::iterator i;
    for (i = others.begin(); i != others.end(); ++i) {
        Player& player = i->second;
        player.visible = !player.samples.empty();
        if (!player.visible)
            continue;

        player.error.east *= keep;
        player.error.north *= keep;
        player.error.up *= keep;
        player.error.yaw *= keep;

        player.shown = target(player, now);
        player.shown.east += player.error.east;
        player.shown.north += player.error.north;
        player.shown.up += player.error.up;
        player.shown.yaw += player.error.yaw;
        player.wheelTurn += player.shown.speed * seconds;
    }
}

void say(const std::string& text) {
    if (!connected() || text.empty())
        return;
    protocol::Writer message(protocol::SAY);
    message.longText(text);
    waiting += message.finish();
    flush();
}

const std::map<int, Player>& players() {
    return others;
}

const std::deque<Line>& lines() {
    return chat;
}

} // namespace net
