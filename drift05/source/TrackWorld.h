#pragma once
#include <vector>

struct TrackChunk {
    int x;
    int z;
    unsigned int seed;
};

// Endless deterministic road. Each streamed chunk is 100 x 100 metres and
// contains a 5 x 5 grid of 20-metre terrain cells. The active window is 5 x 5 chunks.
class TrackWorld {
public:
    static constexpr float CHUNK_SIZE = 100.0f;
    static constexpr int CELLS_PER_CHUNK = 5;
    static constexpr int ACTIVE_RADIUS = 2;

    void update(float playerX, float playerZ);
    const std::vector<TrackChunk>& chunks() const { return activeChunks; }
    float roadCenterX(float z) const;
    float roadHeight(float z) const;
    float roadGrade(float z) const;
    float roadOffset(float x, float z) const;
    int loadedChunkCount() const { return static_cast<int>(activeChunks.size()); }

private:
    std::vector<TrackChunk> activeChunks;
    int lastChunkX = 999999;
    int lastChunkZ = 999999;
    static unsigned int hash2(int x, int z);
    static float hashValue(int i, unsigned int salt);
    static float smoothNoise(float coordinate, unsigned int salt);
    static float smoothStep(float t);
};
