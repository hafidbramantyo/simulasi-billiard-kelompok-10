#include <cstdlib>
#include <ctime>
#include "BilliardDisplay.hpp"

// =====================================================
// MAIN
// Titik masuk program. Seluruh logika ada di class:
//   BilliardDisplay -> window, event loop, pergantian layar
//   Lobby           -> menu awal
//   GameController  -> jalannya permainan
// =====================================================
int main()
{
    srand((unsigned int)time(NULL));

    BilliardDisplay app;
    app.run();

    return 0;
}
