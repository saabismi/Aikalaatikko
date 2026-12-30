#ifndef PROTOCOL_H_INCLUDED
#define PROTOCOL_H_INCLUDED

// The messages between Historyviewer and its server. This file is used by
// both, so it is plain C++98 without anything from Windows or Linux.
//
// A message is two bytes of length and then that many bytes: one byte of
// type and the rest. Numbers are little-endian. A text has its length in
// bytes in front and is UTF-8.

#include <string>

namespace protocol {

const unsigned long MAGIC = 0x414B4941UL; // "AIKA"
const unsigned int VERSION = 1;
const unsigned int DEFAULT_PORT = 28200;
const std::size_t MAXIMUM_LENGTH = 1024; // Of type and body.
const std::size_t MAXIMUM_NAME = 20;     // Characters.
const std::size_t MAXIMUM_CHAT = 200;    // Characters.

enum Type {
    HELLO = 1, // Client: magic, version, colour, name.
    STATE,     // Client: state.
    SAY,       // Client: text.
    WELCOME,   // Server: own number.
    REJECT,    // Server: reason.
    JOIN,      // Server: number, colour, name.
    LEAVE,     // Server: number.
    PLAYER,    // Server: number, state.
    CHAT       // Server: Unix time, colour, name, text.
};

enum Reason { NAME_TAKEN = 1, FULL, OLD_VERSION, BAD_NAME };

// Where one player is. Positions are map coordinates in centimetres, so
// that they mean the same with differently converted city data.
struct State {
    unsigned long time; // Milliseconds on the sender's clock.
    bool driving;       // In the car, otherwise flying.
    long east, north, up;
    int yaw, pitch, roll; // 1/10000 radians, yaw clockwise from north.
    int speed;            // Centimetres per second.
    int steer;            // Front wheels, degrees, positive to the left.
};

class Writer {
public:
    explicit Writer(Type type) : data(2, '\0') { byte(type); }

    void byte(unsigned int value) { data += (char)(value & 255); }
    void word(unsigned int value) { byte(value); byte(value >> 8); }
    void number(unsigned long value) {
        word((unsigned int)(value & 0xFFFF));
        word((unsigned int)((value >> 16) & 0xFFFF));
    }
    void shortText(const std::string& text) {
        byte((unsigned int)text.size());
        data += text.substr(0, 255);
    }
    void longText(const std::string& text) {
        word((unsigned int)text.size());
        data += text;
    }
    void state(const State& s) {
        number(s.time);
        byte(s.driving ? 1 : 0);
        number((unsigned long)s.east);
        number((unsigned long)s.north);
        number((unsigned long)s.up);
        word((unsigned int)s.yaw);
        word((unsigned int)s.pitch);
        word((unsigned int)s.roll);
        word((unsigned int)s.speed);
        byte((unsigned int)s.steer);
    }

    // The whole message, ready to be sent.
    const std::string& finish() {
        const std::size_t length = data.size() - 2;
        data[0] = (char)(length & 255);
        data[1] = (char)((length >> 8) & 255);
        return data;
    }

private:
    std::string data;
};

// Reads the body of one message. ok() is false after reading too far.
class Reader {
public:
    Reader(const char* start, std::size_t length)
        : at((const unsigned char*)start), left(length), good(true) {}

    bool ok() const { return good; }

    unsigned int byte() {
        if (left == 0) {
            good = false;
            return 0;
        }
        --left;
        return *at++;
    }
    unsigned int word() {
        const unsigned int low = byte();
        return low | (byte() << 8);
    }
    unsigned long number() {
        const unsigned long low = word();
        return low | ((unsigned long)word() << 16);
    }
    std::string shortText() { return text(byte()); }
    std::string longText() { return text(word()); }
    State state() {
        State s;
        s.time = number();
        s.driving = byte() != 0;
        s.east = signed32(number());
        s.north = signed32(number());
        s.up = signed32(number());
        s.yaw = signed16(word());
        s.pitch = signed16(word());
        s.roll = signed16(word());
        s.speed = signed16(word());
        const int steer = (int)byte();
        s.steer = steer > 127 ? steer - 256 : steer;
        return s;
    }

private:
    static int signed16(unsigned int value) {
        return value > 32767 ? (int)value - 65536 : (int)value;
    }
    static long signed32(unsigned long value) {
        return value > 0x7FFFFFFFUL
            ? -(long)(0xFFFFFFFFUL - value) - 1
            : (long)value;
    }
    std::string text(std::size_t length) {
        if (length > left) {
            good = false;
            return "";
        }
        const std::string result((const char*)at, length);
        at += length;
        left -= length;
        return result;
    }

    const unsigned char* at;
    std::size_t left;
    bool good;
};

// Take the first whole message out of the received bytes. Returns 1 with a
// message, 0 when more bytes are needed and -1 when the data is nonsense.
inline int take(std::string& received, std::string& message) {
    if (received.size() < 2)
        return 0;
    const std::size_t length = (unsigned char)received[0]
        | ((std::size_t)(unsigned char)received[1] << 8);
    if (length == 0 || length > MAXIMUM_LENGTH)
        return -1;
    if (received.size() < 2 + length)
        return 0;
    message = received.substr(2, length);
    received.erase(0, 2 + length);
    return 1;
}

// Number of characters of a UTF-8 text, or -1 if it is not valid UTF-8 or
// has control characters.
inline int characters(const std::string& text) {
    int count = 0;
    for (std::size_t i = 0; i < text.size(); ++count) {
        const unsigned char first = text[i];
        std::size_t length = 1;
        if (first < 32 || first == 127)
            return -1;
        if (first >= 128) {
            length = first >= 0xC2 && first <= 0xDF ? 2
                : first >= 0xE0 && first <= 0xEF ? 3
                : first >= 0xF0 && first <= 0xF4 ? 4 : 0;
            if (length == 0 || i + length > text.size())
                return -1;
            for (std::size_t k = 1; k < length; ++k) {
                if (((unsigned char)text[i + k] & 0xC0) != 0x80)
                    return -1;
            }
        }
        i += length;
    }
    return count;
}

} // namespace protocol

#endif
