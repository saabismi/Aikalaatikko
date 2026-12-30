#include "multiplayer.h"

#include "car.h"
#include "protocol.h"

#include <mmsystem.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

namespace multiplayer {
namespace {

const double PI = 3.14159265358979323846;
const unsigned long CHAT_TIME = 10000; // Milliseconds it stays visible.
const std::size_t CHAT_LINES = 8;
const int ROW = 20;

struct Colour {
    const char* name;
    unsigned char value[3];
};

const Colour COLOURS[COLOUR_COUNT] = {
    {"Red", {200, 40, 40}},
    {"Orange", {220, 120, 20}},
    {"Yellow", {200, 180, 20}},
    {"Green", {40, 150, 60}},
    {"Blue", {40, 90, 200}},
    {"Purple", {130, 60, 180}},
    {"Pink", {220, 90, 150}},
    {"Grey", {110, 110, 110}}
};

struct Row {
    std::string time, name, text;
    const unsigned char* colour;
};

bool typing = false;
std::string typed; // In the code page of Windows.

std::string choiceFile() {
    return common::programFolder() + "\\multiplayer.ini";
}

std::string convert(const std::string& text, UINT from, UINT to) {
    if (text.empty())
        return "";
    std::vector<WCHAR> wide(text.size() + 1);
    const int count = MultiByteToWideChar(
        from, 0, text.data(), (int)text.size(), &wide[0], (int)wide.size()
    );
    std::vector<char> result(text.size() * 4 + 1);
    const int length = WideCharToMultiByte(
        to, 0, &wide[0], count, &result[0], (int)result.size(), 0, 0
    );
    return std::string(&result[0], length);
}

// ---------------------------------------------------------------------------
// Flat drawing over the city
// ---------------------------------------------------------------------------

void beginFlat(const Screen& screen) {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, screen.width, screen.height, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_FOG);
    glDisable(GL_ALPHA_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void endFlat() {
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopAttrib();
}

void panel(int left, int top, int right, int bottom) {
    glBegin(GL_QUADS);
    glVertex2i(left, top);
    glVertex2i(left, bottom);
    glVertex2i(right, bottom);
    glVertex2i(right, top);
    glEnd();
}

void text(const Screen& screen, int x, int y, const std::string& value) {
    glRasterPos2i(x, y);
    glListBase(screen.font);
    glCallLists((GLsizei)value.size(), GL_UNSIGNED_BYTE, value.data());
}

// White letters with a thin black edge, readable on every colour. The edge
// is the same text in black, drawn one pixel to every side.
void outlinedText(
    const Screen& screen, int x, int y, const std::string& value
) {
    glColor3f(0, 0, 0);
    for (int dx = -1; dx <= 1; ++dx) {
        for (int dy = -1; dy <= 1; ++dy) {
            if (dx || dy)
                text(screen, x + dx, y + dy, value);
        }
    }
    glColor3f(1, 1, 1);
    text(screen, x, y, value);
}

void nameTag(
    const Screen& screen, int x, int y,
    const std::string& name, const unsigned char colour[3], int alpha
) {
    const int width = (int)name.size() * screen.fontWidth;
    glColor4ub(colour[0], colour[1], colour[2], (GLubyte)alpha);
    panel(x - 4, y - 15, x + width + 4, y + 5);
    outlinedText(screen, x, y, name);
}

// A diamond for a player who is flying.
void drawMarker(double x, double y, double z, const unsigned char colour[3]) {
    const double size = 0.9;
    const double corners[4][2] = { {1, 0}, {0, 1}, {-1, 0}, {0, -1} };

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glDisable(GL_ALPHA_TEST);
    glBegin(GL_TRIANGLES);
    for (int half = -1; half <= 1; half += 2) {
        for (int i = 0; i < 4; ++i) {
            // Every face a little different, so that the shape shows.
            const double shade = (half > 0 ? 1.0 : 0.6) - (i % 2) * 0.2;
            glColor3ub(
                (GLubyte)(colour[0] * shade),
                (GLubyte)(colour[1] * shade),
                (GLubyte)(colour[2] * shade)
            );
            const double* a = corners[i];
            const double* b = corners[(i + 1) % 4];
            glVertex3d(x, y + half * size * 1.4, z);
            glVertex3d(x + a[0] * size, y, z + a[1] * size);
            glVertex3d(x + b[0] * size, y, z + b[1] * size);
        }
    }
    glEnd();
    glPopAttrib();
}

} // namespace

const char* colourName(int colour) {
    return COLOURS[colour].name;
}

const unsigned char* colourValue(int colour) {
    return COLOURS[colour].value;
}

Choice loadChoice(const std::string& usualServer) {
    const std::string file = choiceFile();
    Choice choice;
    choice.multiplayer =
        common::iniText(file, "Multiplayer", "multiplayer") == "1";
    choice.name = common::iniText(file, "Multiplayer", "name");
    choice.server = common::iniText(file, "Multiplayer", "server");
    if (choice.server.empty())
        choice.server = usualServer;
    choice.colour = std::max(0, std::min(COLOUR_COUNT - 1,
        (int)GetPrivateProfileIntA(
            "Multiplayer", "colour", 4, file.c_str()
        )));
    return choice;
}

void saveChoice(const Choice& choice) {
    const std::string file = choiceFile();
    char colour[8];
    std::sprintf(colour, "%d", choice.colour);
    // Without write access, for example on a CD, nothing is remembered.
    WritePrivateProfileStringA("Multiplayer", "multiplayer",
        choice.multiplayer ? "1" : "0", file.c_str());
    WritePrivateProfileStringA("Multiplayer", "name",
        choice.name.c_str(), file.c_str());
    WritePrivateProfileStringA("Multiplayer", "server",
        choice.server.c_str(), file.c_str());
    WritePrivateProfileStringA("Multiplayer", "colour",
        colour, file.c_str());
}

std::string toUtf8(const std::string& value) {
    return convert(value, CP_ACP, CP_UTF8);
}

std::string fromUtf8(const std::string& value) {
    return convert(value, CP_UTF8, CP_ACP);
}

void drawPlayers(
    double cameraX, double cameraY, double cameraZ,
    double originX, double originY, double originZ,
    bool wireframe
) {
    std::map<int, net::Player>::const_iterator i;
    for (i = net::players().begin(); i != net::players().end(); ++i) {
        const net::Player& player = i->second;
        if (!player.visible)
            continue;

        const double x = player.shown.east - originX;
        const double y = player.shown.up - originZ;
        const double z = originY - player.shown.north;

        if (player.shown.driving && car::available()) {
            car::Look look;
            look.x = x;
            look.y = y;
            look.z = z;
            look.heading = player.shown.yaw;
            look.pitch = player.shown.pitch;
            look.roll = player.shown.roll;
            look.steering = player.shown.steer;
            look.rolled = player.wheelTurn;
            look.paint = player.colour;
            car::draw(look, cameraX, cameraY, cameraZ, wireframe);
        } else {
            drawMarker(
                x - cameraX, y - cameraY, z - cameraZ, player.colour
            );
        }
    }
}

void drawNames(
    const Screen& screen,
    double cameraX, double cameraY, double cameraZ,
    double originX, double originY, double originZ
) {
    GLdouble view[16], projection[16];
    glGetDoublev(GL_MODELVIEW_MATRIX, view);
    glGetDoublev(GL_PROJECTION_MATRIX, projection);

    beginFlat(screen);
    std::map<int, net::Player>::const_iterator i;
    for (i = net::players().begin(); i != net::players().end(); ++i) {
        const net::Player& player = i->second;
        if (!player.visible)
            continue;

        const double point[4] = {
            player.shown.east - originX - cameraX,
            player.shown.up - originZ - cameraY
                + (player.shown.driving ? 2.3 : 1.8),
            originY - player.shown.north - cameraZ,
            1
        };
        double eye[4], clip[4];
        for (int row = 0; row < 4; ++row) {
            eye[row] = 0;
            for (int k = 0; k < 4; ++k)
                eye[row] += view[k * 4 + row] * point[k];
        }
        for (int row = 0; row < 4; ++row) {
            clip[row] = 0;
            for (int k = 0; k < 4; ++k)
                clip[row] += projection[k * 4 + row] * eye[k];
        }
        if (clip[3] <= 0.1) // Behind the camera.
            continue;

        const std::string name = fromUtf8(player.name);
        const int x = (int)((clip[0] / clip[3] + 1) / 2 * screen.width)
            - (int)name.size() * screen.fontWidth / 2;
        const int y = (int)((1 - clip[1] / clip[3]) / 2 * screen.height);
        if (x < -200 || x > screen.width || y < 0 || y > screen.height + 20)
            continue;
        nameTag(screen, x, y, name, player.colour, 150);
    }
    endFlat();
}

void openChat() {
    typing = true;
    typed.clear();
}

void closeChat() {
    typing = false;
    typed.clear();
}

bool chatOpen() {
    return typing;
}

void typeCharacter(unsigned int character) {
    if (!typing)
        return;
    if (character == 8) { // Backspace.
        if (!typed.empty())
            typed.erase(typed.size() - 1);
    } else if (character >= 32 && character != 127 && character < 256
        && typed.size() < protocol::MAXIMUM_CHAT) {
        typed += (char)character;
    }
}

void sendChat() {
    net::say(toUtf8(typed));
    closeChat();
}

void drawChat(const Screen& screen, unsigned long now) {
    const std::deque<net::Line>& lines = net::lines();
    const bool recent = !lines.empty()
        && now - lines.back().added < CHAT_TIME;
    if (!typing && !recent)
        return;

    // Rows of the panel. A long message goes on to the next ones.
    const std::size_t width = (std::size_t)std::max(
        20, std::min(90, (screen.width - 40) / screen.fontWidth)
    );
    std::vector<Row> rows;

    const std::size_t first =
        lines.size() > CHAT_LINES ? lines.size() - CHAT_LINES : 0;
    for (std::size_t i = first; i < lines.size(); ++i) {
        const net::Line& line = lines[i];
        char clock[8] = "";
        if (const std::tm* local = std::localtime(&line.time))
            std::sprintf(clock, "%02d:%02d", local->tm_hour, local->tm_min);

        Row row;
        row.time = clock;
        row.name = line.notice ? "" : fromUtf8(line.name);
        row.colour = line.colour;

        const std::string message = fromUtf8(line.text);
        std::size_t at = 0;
        do {
            const std::size_t used = row.time.size()
                + (row.name.empty() ? 1 : row.name.size() + 3);
            const std::size_t room =
                width > used + 10 ? width - used : 10;
            std::size_t length = std::min(room, message.size() - at);
            // Break between words when there is a space far enough.
            if (at + length < message.size()) {
                const std::size_t space = message.rfind(' ', at + length);
                if (space != std::string::npos && space > at + length / 2)
                    length = space - at + 1;
            }
            row.text = message.substr(at, length);
            rows.push_back(row);
            at += length;
            row.time.assign(row.time.size(), ' ');
            row.name.clear();
        } while (at < message.size());
    }

    std::vector<std::string> input;
    if (typing) {
        std::string line = "Say: " + typed + "_";
        for (std::size_t at = 0; at < line.size(); at += width)
            input.push_back(line.substr(at, width));
    }

    const int height = (int)(rows.size() + input.size()) * ROW + 8;
    const int left = 4;
    const int top = screen.height - 4 - height;

    beginFlat(screen);
    glColor4f(0.08f, 0.08f, 0.08f, 0.65f);
    panel(left, top,
        left + (int)width * screen.fontWidth + 24, screen.height - 4);

    int y = top + 18;
    for (std::size_t i = 0; i < rows.size(); ++i, y += ROW) {
        const Row& row = rows[i];
        int x = left + 8;
        glColor3f(0.75f, 0.75f, 0.75f);
        text(screen, x, y, row.time);
        x += (int)(row.time.size() + 1) * screen.fontWidth;
        if (!row.name.empty()) {
            nameTag(screen, x + 3, y, row.name, row.colour, 220);
            x += (int)(row.name.size() + 2) * screen.fontWidth;
        }
        glColor3f(1, 1, 1);
        text(screen, x, y, row.text);
    }
    for (std::size_t i = 0; i < input.size(); ++i, y += ROW) {
        glColor3f(1.0f, 0.85f, 0.0f);
        text(screen, left + 8, y, input[i]);
    }
    endFlat();
}

} // namespace multiplayer
