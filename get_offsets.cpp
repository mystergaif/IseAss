#include <iostream>
#include <cstddef>

// Dummy structures to match Assault Cube's classes roughly for offset checking
// Or I can copy the actual source headers if I can include them.
// Let's try to just use the game's headers directly.

#include "/home/myster_gaif/Documents/Reverse_Enginering/game/AssaultCubev/AssaultCube1.3.0.2/source/src/cube.h"

int main() {
    std::cout << "playerent offsets:" << std::endl;
    std::cout << "o: " << offsetof(playerent, o) << std::endl;
    std::cout << "yaw: " << offsetof(playerent, yaw) << std::endl;
    std::cout << "health: " << offsetof(playerent, health) << std::endl;
    std::cout << "team: " << offsetof(playerent, team) << std::endl;
    std::cout << "name: " << offsetof(playerent, name) << std::endl;
    return 0;
}
