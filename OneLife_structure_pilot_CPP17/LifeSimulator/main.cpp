#include "Game.h"

#ifdef _WIN32
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    // 소스는 UTF-8이다. Windows 콘솔 입출력도 같은 인코딩으로 맞춘다.
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    Game game;
    game.run();
    return 0;
}
