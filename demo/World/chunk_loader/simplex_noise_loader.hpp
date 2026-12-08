#pragma once
#include "chunk_loader.hpp"
#include "noise/SimplexNoise.h"
using TChunkAddr = glm::i64vec3;

class SimplexNoiseLoader : public IChunkLoader<TChunkAddr>
{

private:
    int _chunkSide;
    SimplexNoise _noise;

public:
    SimplexNoiseLoader(int chunkSide) : _chunkSide(chunkSide)
    {
        _noise = SimplexNoise(.012f, .1f);
    };
    ~SimplexNoiseLoader() {};

    /// <summary>
    /// Сгенерируем белый шум
    /// </summary>
    Chunk LoadChunk(TChunkAddr addr) override;
};