#ifndef MULTIPLAYER_H_INCLUDED
#define MULTIPLAYER_H_INCLUDED

// What multiplayer shows on the screen: the others, their name tags and the
// chat. Also the choices of the start window.

#include "common.h"
#include "net.h"

#include <string>

namespace multiplayer {

// The choices are remembered in multiplayer.ini next to the program.
struct Choice {
    bool multiplayer;
    std::string name;   // In the code page of Windows, as typed.
    std::string server;
    int colour;         // Of the name tag.
};

const int COLOUR_COUNT = 8;
const char* colourName(int colour);
const unsigned char* colourValue(int colour);

Choice loadChoice(const std::string& usualServer);
void saveChoice(const Choice& choice);

std::string toUtf8(const std::string& text);
std::string fromUtf8(const std::string& text);

struct Screen {
    int width, height;
    GLuint font; // Display lists of the 256 characters.
    int fontWidth;
};

// The cars and markers of the others. The modelview matrix must hold only
// the camera rotation; the camera is in viewer coordinates.
void drawPlayers(
    double cameraX, double cameraY, double cameraZ,
    double originX, double originY, double originZ,
    bool wireframe
);

// Their names above them. Call with the world matrices still in place.
void drawNames(
    const Screen& screen,
    double cameraX, double cameraY, double cameraZ,
    double originX, double originY, double originZ
);

// The chat.
void openChat();
void closeChat();
bool chatOpen();
void typeCharacter(unsigned int character); // From WM_CHAR.
void sendChat();
void drawChat(const Screen& screen, unsigned long now);

} // namespace multiplayer

#endif
