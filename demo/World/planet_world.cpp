#include "planet_world.hpp"
#include "Factories/VkImageFactory.hpp"
#include "Factories/VkMeshFactory.hpp"
#include "cubesphere/coordinates.hpp"

GPlanetWorld::GPlanetWorld(std::shared_ptr<RenderScope> InScope)
	: IWorld(InScope)
{
	const int radius = 4;
	_atlass = ChunkAtlass(radius, CHUNK_ROW, CHUNK_SIZE);

	size_t count = _atlass.BufferSize();
	size_t stride = ChunkMeshfactory::ChunkSize;

	_vertexMemoryPool = std::make_shared<GGPuMemoryPool>(Scope, EBufferFlags::Vertex, stride * sizeof(CompressedVertex), count);
	_indexMemoryPool = std::make_shared<GGPuMemoryPool>(Scope, EBufferFlags::Index, stride * sizeof(uint16_t), count);
}

GPlanetWorld::~GPlanetWorld()
{
	// _chunks.clear();
	_debugSphere = nullptr;
}

const std::map<CubeSide, std::array<int, 3>> m = {
	{CubeSide::Bottom, 	std::array<int, 3>{0,2,1}},
	{CubeSide::Up, 		std::array<int, 3>{0,2,1}},
	{CubeSide::Left,	std::array<int, 3>{1,2,0}},
	{CubeSide::Right,	std::array<int, 3>{1,2,0}},
	{CubeSide::Back,	std::array<int, 3>{0,1,2}},
	{CubeSide::Forward,	std::array<int, 3>{0,1,2}},
};

void GPlanetWorld::updateChunks(const GCamera &Camera)
{
#if 1
	// TODO
	double d_xy = static_cast<float>(debug_subdivisions / 8);
	double dxy = 1.f / static_cast<float>(debug_subdivisions / 8);
	glm::dvec3 rotate = glm::dvec3{0};

	glm::dvec3 planetOrigin = glm::dvec3{0};
	glm::dvec3 cameraOrigin = Camera.GetWorldMatrix().GetPosition();
	glm::dvec3 dir = glm::normalize(cameraOrigin - planetOrigin);

	double s = 0; 
	double t = 0; 
	int rgMod = 1;

	auto side = GetSide(dir);
	switch(side)
	{
		case (CubeSide::Bottom):
			rgMod = -1;
		case (CubeSide::Up):
			s = dir.x / dir.y;
			t = dir.z / dir.y;
			// rotate.x = 0;
			// rotate.z = 0;
			break;
		case (CubeSide::Left):
			rgMod = -1;
		case (CubeSide::Right):
			s = dir.y / dir.x;
			t = dir.z / dir.x;
			// rotate.y = -90;
			// rotate.z = -90;
			break;
		case (CubeSide::Back):
			rgMod = -1;
		case (CubeSide::Forward):
			s = dir.x / dir.z;
			t = dir.y / dir.z;
			// rotate.x = 90;
			// rotate.z = 90;
			break;
	}
	
	glm::dquat rot = glm::dvec3(glm::radians(rotate.x), glm::radians(rotate.y), glm::radians(rotate.z));
	
	uint32_t x = static_cast<uint32_t>(floor((s / 2 + .5) * (d_xy)));
	uint32_t y = static_cast<uint32_t>(floor((t / 2 + .5) * (d_xy)));
	
	glm::dvec3 v_0{0};
	glm::dvec3 v_1{0};
	glm::dvec3 v_2{0};
	glm::dvec3 v_3{0};

	auto arr = m.at(side);

	v_0[arr[0]] = x;
	v_1[arr[0]] = x + 1;
	v_2[arr[0]] = x;
	v_3[arr[0]] = x + 1;
	v_0[arr[1]] = y;
	v_1[arr[1]] = y;
	v_2[arr[1]] = y + 1;
	v_3[arr[1]] = y + 1;
	v_0[arr[2]] = d_xy;
	v_1[arr[2]] = d_xy;
	v_2[arr[2]] = d_xy;
	v_3[arr[2]] = d_xy;

	MeshVertex v0{.position = rgMod * GEllipsoid::Rg * glm::normalize(v_0 - (d_xy * .5))};
	MeshVertex v1{.position = rgMod * GEllipsoid::Rg * glm::normalize(v_1 - (d_xy * .5))};
	MeshVertex v2{.position = rgMod * GEllipsoid::Rg * glm::normalize(v_2 - (d_xy * .5))};
	MeshVertex v3{.position = rgMod * GEllipsoid::Rg * glm::normalize(v_3 - (d_xy * .5))};

	v0.normal = glm::normalize(v0.position);
	v1.normal = glm::normalize(v1.position);
	v2.normal = glm::normalize(v2.position);
	v3.normal = glm::normalize(v3.position);

	std::vector<MeshVertex> vertices = {
		v0, v1, v2, v3};

	std::vector<uint32_t> indices = {
		0, 1, 2,
		1, 2, 3};

	auto Mesh = GVkMeshFactory::Mesh(Scope, vertices, indices);
	_debugChunkArea->AddComponent<GDrawable>(Mesh, _debugMaterial);
#else
	static glm::ivec3 prevPos = ChunkAtlass::ChunkGlobalId(Camera.GetWorldMatrix().GetPosition());

	glm::ivec3 camPos = ChunkAtlass::ChunkGlobalId(Camera.GetWorldMatrix().GetPosition());

	if (camPos != prevPos)
	{
		prevPos = camPos;
		// _initVoxels(Scope, prevPos);
		_atlass.RecalculateDelta(prevPos);
		_redrawDirtyChunks();
	}
#endif
}

void GPlanetWorld::_initVoxels(const glm::vec3 &position)
{
	// _chunks.clear();
	_atlass.RecalculateAll(position.x, position.y, position.z);

	if (!_debugMaterial || !_debugMaterialWire)
	{
		MaterialDescriptor debugMaterial;
		debugMaterial.SubmeshTextures.push_back(TexturePack{.Albedo = GVkImageFactory::SolidColor(Scope, COLOR(128, 255, 0))});
		debugMaterial.Compressed = true;
		// debugMaterial.PolygonMode = VK_POLYGON_MODE_LINE;
		// debugMaterial.CullMode = VK_CULL_MODE_NONE;

		MaterialDescriptor debugMaterialWire;
		debugMaterialWire.SubmeshTextures.push_back(TexturePack{.Albedo = GVkImageFactory::SolidColor(Scope, COLOR(0, 255, 0))});
		debugMaterialWire.PolygonMode = VK_POLYGON_MODE_LINE;
		debugMaterial.Compressed = true;

		_debugMaterial = GMeshMaterial::Create(Scope, debugMaterial);
		_debugMaterialWire = GMeshMaterial::Create(Scope, debugMaterialWire);
	}

	_vertexMemoryPool->Clear(); _indexMemoryPool->Clear();

	for (auto& [p, c] : _atlass.GetChunks())
	{
		if (auto mesh = _meshFactory.ChunkToMesh(Scope, _vertexMemoryPool, _indexMemoryPool, &c, _atlass, p))
		{
			std::shared_ptr<GActor> chunk = NewActor();

			chunk->AddComponent<GDrawable>(mesh, _debugMaterial);
			chunk->SetPosition(p);
			c.Mesh = chunk;
		}

		c.dirty = false;
	}

	_vertexMemoryPool->Flush(); _indexMemoryPool->Flush();
}

void GPlanetWorld::_redrawDirtyChunks()
{
	for (auto& [p, c] : _atlass.GetChunks())
	{
		if (!c.dirty)
			continue;

		if (auto mesh = _meshFactory.ChunkToMesh(Scope, _vertexMemoryPool, _indexMemoryPool, &c, _atlass, p))
		{
			std::shared_ptr<GActor> chunk = NewActor();

			chunk->AddComponent<GDrawable>(mesh, _debugMaterial);
			chunk->SetPosition(p);
			c.Mesh = chunk;
		}

		c.dirty = false;
	}

	_vertexMemoryPool->Flush(); _indexMemoryPool->Flush();
}

void GPlanetWorld::_initDebug()
{
	auto mesh = GVkMeshFactory::QuadrilateralSphere(
		  Scope
		, GEllipsoid::Rg
		, debug_subdivisions);

	MaterialDescriptor debugMaterial;
	debugMaterial.SubmeshTextures.push_back(TexturePack{.Albedo = GVkImageFactory::SolidColor(Scope, COLOR(255, 255, 0))});
	debugMaterial.PolygonMode = VK_POLYGON_MODE_LINE;
	debugMaterial.CullMode = VK_CULL_MODE_NONE;

	_debugSphere = NewActor();
	// _debugSphere->Translate({0, -GEllipsoid::Rg, 0});
	_debugSphere->AddComponent<GDrawable>(mesh, GMeshMaterial::Create(Scope, debugMaterial));

	MaterialDescriptor chunkMaterial;
	chunkMaterial.SubmeshTextures.push_back(TexturePack{.Albedo = GVkImageFactory::SolidColor(Scope, COLOR(255, 0, 0))});
	chunkMaterial.CullMode = VK_CULL_MODE_NONE;
	chunkMaterial.PolygonMode = VK_POLYGON_MODE_FILL;
	_debugMaterial = GMeshMaterial::Create(Scope, chunkMaterial);

	_debugChunkArea = NewActor();
	// _debugChunkArea->AddComponent<GDrawable>(nullptr, _debugMaterial);
	_debugChunkArea->Translate({0, -512.f, 0});
}