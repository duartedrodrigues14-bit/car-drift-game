#include "../source/TrackWorld.h"
#include <cassert>
#include <cmath>
#include <iostream>

int main() {
    TrackWorld world;
    world.update(0.0f, 0.0f);
    assert(world.loadedChunkCount() == 25);
    assert(std::fabs(world.roadCenterX(0.0f)) < 0.001f);
    assert(std::fabs(world.roadHeight(0.0f)) < 0.001f);
    const float a = world.roadCenterX(219.99f);
    const float b = world.roadCenterX(220.01f);
    assert(std::fabs(b-a) < 0.05f);
    const float h1 = world.roadHeight(259.99f);
    const float h2 = world.roadHeight(260.01f);
    assert(std::fabs(h2-h1) < 0.05f);
    assert(std::isfinite(world.roadGrade(1000.0f)));
    assert(std::fabs(world.roadOffset(world.roadCenterX(500.0f),500.0f)) < 0.001f);
    world.update(350.0f, 420.0f);
    assert(world.loadedChunkCount() == 25);
    std::cout << "TrackWorld OK: 25 chunks, 5x5 cells, continuous road and height.\n";
    return 0;
}
