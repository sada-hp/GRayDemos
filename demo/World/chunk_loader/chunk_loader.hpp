#pragma once
#include "base.hpp"


/// <summary>
/// Загружает чанки из сторонних источников
/// </summary>
template<typename T>
class IChunkLoader {
protected:
	uint32_t _chunkSide = 16;

public:
	//virtual ~IChunkLoader() = default;

	/// <summary>
	/// Загрузка чанка из внешней среды
	/// </summary>
	virtual Chunk LoadChunk(T address) = 0;
};