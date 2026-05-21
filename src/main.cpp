#include "game/Game.h"

int main()
{
    Game game;
    game.init(1600, 900, "TileMasterAI");

    while (!game.shouldClose())
    {
        game.update();
        game.render();
    }

    game.shutdown();
    return 0;
}
