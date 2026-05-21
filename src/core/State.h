#pragma once
#include "Board.h"
#include "QueueBar.h"

enum class GameState
{
    MainMenu,
    Playing,
    Won,
    Lost
};

struct State
{
    Board board;
    QueueBar queue;
    GameState state{GameState::MainMenu};

    void checkWinLose()
    {
        // Win if all tiles gone
        bool anyVisible = false;
        for (const auto &t : board.tiles())
        {
            if (t.visible)
            {
                anyVisible = true;
                break;
            }
        }
        if (!anyVisible && state == GameState::Playing)
        {
            state = GameState::Won;
            return;
        }
        // Lose if queue full
        if (queue.full() && state == GameState::Playing)
        {
            state = GameState::Lost;
        }
    }
};