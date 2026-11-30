#include "Chess/Chess.hpp"
#include "Chess/Eval.hpp"
#include "Chess/MoveGen.hpp"

void Chess::Init() {
    Board::Init();
    MoveGen::Init();
    Eval::Init();
    Engine::Init();
}
