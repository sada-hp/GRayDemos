#include "planet_app.hpp"
#include "UI/imgui_ui.hpp"

#define IsNotReleased(key) keyStates[key] != EAction::Release
#define IsJustPressed(key) keyStates[key] == EAction::Press
#define IsJustRelease(key) keyStates[key] == EAction::Release

using namespace GEnums;

GPlanetApplication::GPlanetApplication()
	: IGApplication(SWindowParameters{1024, 720, "Procedural planet demo"}), Scope(Window.GetRenderer().GetScope()), world(Window.GetRenderer().GetScope())
{
	engineListener.SetUserPointer(this);
	Window.SetUpEvents(engineListener);
	Window.GetRenderer().AddRenderStage<GUI>(Window);

	engineListener.SubscribeKeyPressEvent(this, &GPlanetApplication::_keyPress);
	engineListener.SubscribeScrollEvent(this, &GPlanetApplication::_wheelScroll);
	engineListener.SubscribeMouseMoveEvent(this, &GPlanetApplication::_mouseMove);
	engineListener.SubscribeMousePressEvent(this, &GPlanetApplication::_mousePress);

	world._initDebug();

	_debugCube = world.NewActor();
	_debugCube->AddComponent<GDrawable>(GVkMeshFactory::Cube(Scope, VOXEL_SIZE / 2, VOXEL_SIZE / 2, VOXEL_SIZE / 2), GMeshMaterial::Create(Scope));
	_debugCube->Translate(-glm::dvec3(100, 0, 400));
	// Camera.GetWorldMatrix().Translate(glm::dvec3{195557,0,6094});
	// Camera.GetWorldMatrix().Move(glm::dvec3(VOXEL_SIZE / 2));
}

GPlanetApplication::~GPlanetApplication()
{
}

void GPlanetApplication::_wheelScroll(GEvents::ScrollDelta Event, void *Data)
{
	camera_speed += Event.y * 100.0;
}

void GPlanetApplication::_mouseMove(GEvents::MousePosition Event, void *Data)
{
	if (mouseStates[GEnums::EMouse::Left] == GEnums::EAction::Press && !GUI::IsFocused())
	{
		const double Mult = 0.3;
		Camera.GetWorldMatrix().Rotate(Mult * Event.delta_y, Mult * -Event.delta_x, 0.0);
	}
}

void GPlanetApplication::_mousePress(GEvents::MousePress Event, void *Data)
{
	mouseStates[Event.key] = Event.action;
}

void GPlanetApplication::_keyPress(GEvents::KeyPress Event, void *Data)
{
	keyStates[Event.key] = Event.action;
}

glm::dvec3 CheckVoxelIntersection(glm::dvec3 voxel_pos, glm::dvec3 camera_pos, glm::dvec3 dir, double &tBest)
{
	tBest = std::numeric_limits<double>::infinity();
	int axis = -1;
	bool positive = false;

	glm::dvec3 l = voxel_pos;
	glm::dvec3 h = voxel_pos + VOXEL_SIZE;

	for (int i = 0; i < 3; i++)
	{
		if (dir[i] < 1e-9 && dir[i] > -1e-9)
			continue;

		bool pos = dir[i] > 0.0;
		double t = ((pos ? h[i] : l[i]) - camera_pos[i]) / dir[i]; // t >= 0, т.к. точка внутри

		if (t < tBest)
		{
			tBest = t;
			axis = i;
			positive = pos;
		}
	}
	static const glm::dvec3 faces[3][2] = {
		{glm::dvec3{-1, 0, 0}, glm::dvec3{1, 0, 0}},
		{glm::dvec3{0, -1, 0}, glm::dvec3{0, 1, 0}},
		{glm::dvec3{0, 0, -1}, glm::dvec3{0, 0, 1}},
	};

	return faces[axis][positive];
}

void GPlanetApplication::_destroyVoxel()
{
	glm::dvec3 pos = Camera.GetWorldMatrix().GetPosition();
	glm::dvec3 fwd = Camera.GetWorldMatrix().GetForward();

	// глобальная позиция вокселя
	glm::dvec3 globalVoxelPos = glm::floor((pos / VOXEL_SIZE)) * VOXEL_SIZE;
	// глобальная позиция чанка
	glm::dvec3 globalChunkPos = glm::floor((pos / CHUNK_SIZE)) * CHUNK_SIZE;
	// локальная позиция чанка
	glm::dvec3 voxelPosToCheck = glm::floor((globalVoxelPos - globalChunkPos) / VOXEL_SIZE);

	const int maxReach = 10;
	double t = 0;
	int reach = 1;

	while (reach <= maxReach)
	{
		// Сторона с которой столкнулся смотрящий из камеры вектор
		auto fc = CheckVoxelIntersection(globalVoxelPos, pos + fwd * t, fwd, t);
		globalVoxelPos += fc * VOXEL_SIZE;

		// Чанк, в котором находится воксель
		auto c = world._atlass.GetChunkInPoint(globalVoxelPos);
		if (c)
		{
			voxelPosToCheck += fc;
			for (int fc_i = 0; fc_i < 3; fc_i++)
			{
				if (voxelPosToCheck[fc_i] < 0)
					voxelPosToCheck[fc_i] += CHUNK_ROW;
				if (voxelPosToCheck[fc_i] >= CHUNK_ROW)
					voxelPosToCheck[fc_i] -= CHUNK_ROW;
			}
			int i = voxelPosToCheck.x + voxelPosToCheck.y * CHUNK_ROW + voxelPosToCheck.z * CHUNK_SQARE;

			if (c->VoxelArray[i].type == 0)
			{
				reach++;
				continue;
			}

			for (int fc_i = 0; fc_i < 3; fc_i++)
			{
				if (voxelPosToCheck[fc_i] < 1e-6 || voxelPosToCheck[fc_i] >= CHUNK_ROW - 1)
				{
					glm::dvec3 neighbour_chunk_pos = globalVoxelPos;
					neighbour_chunk_pos[fc_i] +=
						voxelPosToCheck[fc_i] < 1e-6
							? -VOXEL_SIZE
							: +VOXEL_SIZE;

					Chunk *neighbour_chunk = world._atlass.GetChunkInPoint(neighbour_chunk_pos);
					if (neighbour_chunk)
					{
						neighbour_chunk->dirty = true;
					}
				}
			}

			c->dirty = true;
			c->VoxelArray[i].type = 0;

			world._redrawDirtyChunks();
			break;
		}
		else
		{
			break;
		}
	}
}

const int radians_arr[] = {0, 90, 180, -90};
int selected_radisns[] = {0,0,0};

void RadiansWrap(GPlanetWorld& world, int id){
	selected_radisns[id]++;
	if (selected_radisns[id] >= 4) selected_radisns[id] = 0;
	world.radians[id] = radians_arr[selected_radisns[id]];
}

void GPlanetApplication::_updateCamera(float Delta)
{
	glm::vec3 translation(0.0);

	if (Released(EKey::Key_1)) RadiansWrap(world, 0);
	if (Released(EKey::Key_2)) RadiansWrap(world, 1);
	if (Released(EKey::Key_3)) RadiansWrap(world, 2);

	if (Released(EKey::R))
	{
		camera_speed = DEFAULT_CAMERA_SPEED;
		Camera.GetWorldMatrix().SetPosition(glm::dvec3{0., GEllipsoid::Rg, 0.});
		auto m = Camera.GetWorldMatrix().LookAt(glm::dvec3{0, GEllipsoid::Rg, 1});
		// world._redrawDirtyChunks(Scope);
		// auto prevPos = Camera.GetWorldMatrix().GetPosition();
		// world._initVoxels(prevPos);
	}

	if (mouseStates[EMouse::Middle] != EAction::Release)
	{
		_destroyVoxel();
	}

	if (IsNotReleased(EKey::W))
		translation.z += camera_speed * Delta;

	if (IsNotReleased(EKey::S))
		translation.z -= camera_speed * Delta;

	if (IsNotReleased(EKey::A))
		translation.x += camera_speed * Delta;

	if (IsNotReleased(EKey::D))
		translation.x -= camera_speed * Delta;

	if (IsNotReleased(EKey::E) || IsNotReleased(EKey::Space))
		translation.y += camera_speed * Delta;

	if (IsNotReleased(EKey::Q) || IsNotReleased(EKey::LeftControl))
		translation.y -= camera_speed * Delta;

	if (translation.x != 0.0 || translation.y != 0.0 || translation.z != 0.0)
	{
		Camera.GetWorldMatrix().Move(translation);
	}
}

void GPlanetApplication::Update(float Delta)
{
	double time = glfwGetTime();

	Window.SetTitle(("Procedural planet demo " + std::format("{:.1f}", 1.0 / Delta)).c_str());
	_updateCamera(Delta);

	_debugCube->GetTransform().GetLocalMatrix().Translate(glm::vec3{0.0, Delta * 100.0 * glm::sin(glm::fract(time) * glm::two_pi<double>()), 0.0});
	_debugCube->GetTransform().GetLocalMatrix().Rotate(0.f, Delta * 360.f, 0.f);

	world.updateChunks(Camera);
}