#include "TrackWorld.h"
#include <cmath>

float TrackWorld::smoothStep(float t) {
    t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    return t * t * (3.0f - 2.0f * t);
}

unsigned int TrackWorld::hash2(int x, int z) {
    unsigned int h = 2166136261u;
    h = (h ^ static_cast<unsigned int>(x)) * 16777619u;
    h = (h ^ static_cast<unsigned int>(z)) * 16777619u;
    h ^= h >> 13; h *= 1274126177u; h ^= h >> 16;
    return h;
}

float TrackWorld::hashValue(int i, unsigned int salt) {
    unsigned int h = hash2(i, static_cast<int>(salt));
    return (static_cast<float>(h & 0x00ffffffu) / 8388607.5f) - 1.0f;
}

float TrackWorld::smoothNoise(float coordinate, unsigned int salt) {
    const int cell = static_cast<int>(std::floor(coordinate));
    const float t = smoothStep(coordinate - static_cast<float>(cell));
    const float a = hashValue(cell, salt);
    const float b = hashValue(cell + 1, salt);
    return a + (b - a) * t;
}

void TrackWorld::update(float playerX, float playerZ) {
    const int cx = static_cast<int>(std::floor(playerX / CHUNK_SIZE));
    const int cz = static_cast<int>(std::floor(playerZ / CHUNK_SIZE));
    if (cx == lastChunkX && cz == lastChunkZ && activeChunks.size() == 25u) return;
    lastChunkX = cx; lastChunkZ = cz;
    activeChunks.clear();
    activeChunks.reserve(25);
    for (int dz = -ACTIVE_RADIUS; dz <= ACTIVE_RADIUS; ++dz) {
        for (int dx = -ACTIVE_RADIUS; dx <= ACTIVE_RADIUS; ++dx) {
            const int x = cx + dx;
            const int z = cz + dz;
            activeChunks.push_back({x, z, hash2(x, z)});
        }
    }
}

// Smooth waypoint interpolation creates straights, broad bends and tighter
// linked curves without discontinuities at chunk boundaries.
float TrackWorld::roadCenterX(float z) const {
    const float waypoint = z / 220.0f;
    const int i = static_cast<int>(std::floor(waypoint));
    const float t = smoothStep(waypoint - static_cast<float>(i));
    const float a = hashValue(i, 0x51a7u) * 34.0f;
    const float b = hashValue(i + 1, 0x51a7u) * 34.0f;
    const float broad = a + (b - a) * t;
    const float detail = smoothNoise(z / 115.0f, 0x9b31u) * 4.5f;
    const float origin = hashValue(0, 0x51a7u) * 34.0f + smoothNoise(0.0f, 0x9b31u) * 4.5f;
    return broad + detail - origin;
}

float TrackWorld::roadHeight(float z) const {
    const float waypoint = z / 260.0f;
    const int i = static_cast<int>(std::floor(waypoint));
    const float t = smoothStep(waypoint - static_cast<float>(i));
    const float a = hashValue(i, 0x72d5u) * 13.0f;
    const float b = hashValue(i + 1, 0x72d5u) * 13.0f;
    const float rolling = smoothNoise(z / 95.0f, 0x31c7u) * 2.2f;
    const float origin = hashValue(0, 0x72d5u) * 13.0f + smoothNoise(0.0f, 0x31c7u) * 2.2f;
    return a + (b - a) * t + rolling - origin;
}

float TrackWorld::roadGrade(float z) const {
    const float sample = 1.5f;
    return (roadHeight(z + sample) - roadHeight(z - sample)) / (2.0f * sample);
}

float TrackWorld::roadOffset(float x, float z) const {
    return x - roadCenterX(z);
}
