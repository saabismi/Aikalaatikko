#ifndef NET_H_INCLUDED
#define NET_H_INCLUDED

// The connection to the multiplayer server, the other players and the chat
// lines. Uses Winsock 1.1, which every Windows since 95 has. Nothing here
// draws; multiplayer.cpp does that.

#include <ctime>
#include <deque>
#include <map>
#include <string>

namespace net {

// Where one player is, in map coordinates (metres) and radians.
struct Pose {
    bool driving;
    double east, north, up;
    double yaw, pitch, roll; // Yaw clockwise from north.
    double speed;            // Metres per second, negative in reverse.
    double steer;            // Front wheels, positive to the left.
};

struct Sample {
    double time; // Milliseconds on the sender's clock, from the first one.
    Pose pose;
};

struct Player {
    std::string name; // UTF-8.
    unsigned char colour[3];

    Pose shown;          // Where to draw them now.
    bool visible;        // False until their place is known.
    double wheelTurn;    // Metres rolled, for turning the wheels.

    std::deque<Sample> samples;
    unsigned long firstTime; // Sender's clock of the first sample.
    unsigned long firstHere; // Our clock when it came.
    double delay;            // Smallest seen travel time of a sample.
    Pose error;              // Faded away, so that nobody jumps.
};

struct Line {
    std::time_t time;
    bool notice; // Joining, leaving and so on; no name.
    std::string name, text; // UTF-8.
    unsigned char colour[3];
    unsigned long added; // Our clock, for hiding the chat.
};

// Connect and join. Waits a few seconds at most. host may end in ":port".
bool connect(
    const std::string& host,
    const std::string& name,
    const unsigned char colour[3],
    std::string& error
);
bool connected();
void disconnect();

// Call every frame. Sends where we are ten times a second, and moves the
// others.
void update(unsigned long now, const Pose& mine);

void say(const std::string& text);

const std::map<int, Player>& players();
const std::deque<Line>& lines();

} // namespace net

#endif
