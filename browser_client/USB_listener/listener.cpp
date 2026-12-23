#include <cerrno>
#include <cstddef>
#include <cstring>
#include <fcntl.h>
#include <iostream>
#include <string>
#include <termios.h>
#include <unistd.h>

#ifdef __APPLE__
#include <Carbon/Carbon.h>
#include <CoreGraphics/CoreGraphics.h>
#endif

namespace {

using std::cerr;
using std::cout;
using std::endl;

constexpr char CMD_PREFIX[] = "PEDAL CMD:";
constexpr speed_t PEDAL_BAUD = B115200;

enum class PedalCommand {
    PlayPause,
    SeekForward,
    SeekBackward,
    ToggleLoop
};

bool configureSerialPort(int fd)
{
    termios tty;
    if (tcgetattr(fd, &tty) == -1) {
        cerr << "Error reading serial settings: " << std::strerror(errno) << endl;
        return false;
    }

    cfmakeraw(&tty);
    tty.c_cflag &= ~static_cast<tcflag_t>(CSTOPB | CRTSCTS);
    tty.c_cflag |= CLOCAL | CREAD;
    tty.c_iflag &= ~static_cast<tcflag_t>(IXON | IXOFF | IXANY);
    tty.c_cc[VMIN] = 1;
    tty.c_cc[VTIME] = 0;

    if (cfsetispeed(&tty, PEDAL_BAUD) == -1
        || cfsetospeed(&tty, PEDAL_BAUD) == -1
        || tcsetattr(fd, TCSANOW, &tty) == -1) {
        cerr << "Error applying serial settings: " << std::strerror(errno) << endl;
        return false;
    }
    return true;
}

#ifdef __APPLE__
void pressKey(CGKeyCode key)
{
    CGEventRef keyDown = CGEventCreateKeyboardEvent(nullptr, key, true);
    CGEventRef keyUp = CGEventCreateKeyboardEvent(nullptr, key, false);
    if (keyDown && keyUp) {
        CGEventPost(kCGHIDEventTap, keyDown);
        CGEventPost(kCGHIDEventTap, keyUp);
    } else {
        cerr << "Could not create keyboard events" << endl;
    }
    if (keyDown) {
        CFRelease(keyDown);
    }
    if (keyUp) {
        CFRelease(keyUp);
    }
}
#endif

void sendToChromeClient(PedalCommand cmd) {
    switch (cmd) {
        case PedalCommand::ToggleLoop:
            const std::string json =
                R"({"protocol":"playback-pedals","version":1,"command":")"
                + "TOGGLE_LOOP"
                + R"("})";

            std::uint32_t length =
                static_cast<std::uint32_t>(json.size());

            std::fwrite(&length, sizeof(length), 1, stdout);
            std::fwrite(json.data(), 1, json.size(), stdout);
            std::fflush(stdout);
            break;
    }
}

void processLine(const std::string& line)
{
    cout << "Read from serial port: " << line << endl;
    if (line.compare(0, sizeof(CMD_PREFIX) - 1, CMD_PREFIX) != 0) {
        return;
    }

    const auto openBracket = line.find('(');
    const auto closeBracket = line.find(')', openBracket);
    if (openBracket == std::string::npos || closeBracket == std::string::npos
        || closeBracket <= openBracket + 1) {
        cerr << "Unknown pedal command" << endl;
        return;
    }

    const auto command = line.substr(openBracket + 1, closeBracket - openBracket - 1);
    if (command == "HANDLE_PLAYBACK") {
        cout << "Play/pause" << endl;
#ifdef __APPLE__
        pressKey(kVK_ANSI_K);
#endif
        sendToChromeClient(PedalCommand::PlayPause);
    } else if (command == "FF") {
        cout << "Fast forward" << endl;
#ifdef __APPLE__
        pressKey(kVK_ANSI_L);
#endif
        sendToChromeClient(PedalCommand::SeekForward);
    } else if (command == "REWIND") {
        cout << "Rewind" << endl;
#ifdef __APPLE__
        pressKey(kVK_ANSI_J);
#endif
        sendToChromeClient(PedalCommand::SeekBackward);
    } else if (command == "LOOP") {
        sendToChromeClient(PedalCommand::ToggleLoop);
        cout << "Toggle loop" << endl;
    } else {
        cerr << "Unknown pedal command" << endl;
    }
}

int readLoop(int fd)
{
    char buffer[256];
    std::string pending;
    while (true) {
        ssize_t bytesRead;
        do {
            bytesRead = read(fd, buffer, sizeof(buffer));
        } while (bytesRead == -1 && errno == EINTR);

        if (bytesRead == -1) {
            cerr << "Error reading from serial port: " << std::strerror(errno) << endl;
            return 1;
        }
        if (bytesRead == 0) {
            return 0;
        }

        pending.append(buffer, static_cast<std::size_t>(bytesRead));
        std::size_t lineStart = 0;
        auto lineEnd = pending.find('\n');
        while (lineEnd != std::string::npos) {
            auto line = pending.substr(lineStart, lineEnd - lineStart);
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            processLine(line);
            lineStart = lineEnd + 1;
            lineEnd = pending.find('\n', lineStart);
        }
        pending.erase(0, lineStart);
    }
}

} // namespace

int main(int argc, char* argv[])
{
    if (argc != 2) {
        cerr << "Usage: " << argv[0] << " <serial-port>\n";
        return 1;
    }

    const char* portname = argv[1];
    const int fd = open(portname, O_RDWR | O_NOCTTY | O_SYNC);
    if (fd == -1) {
        cerr << "Error opening " << portname << ": " << std::strerror(errno) << endl;
        return 1;
    }

    if (!configureSerialPort(fd)) {
        close(fd);
        return 1;
    }

    constexpr char message[] = "Hello, Serial Port!";
    if (write(fd, message, sizeof(message) - 1) == -1) {
        cerr << "Error writing to serial port: " << std::strerror(errno) << endl;
    }

    const int status = readLoop(fd);
    close(fd);
    return status;
}
