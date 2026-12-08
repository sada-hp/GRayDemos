#pragma once
#include "UI/imgui_ui.hpp"
#include "Engine/application.hpp"
#include "Engine/event_listener.hpp"
#include "World/planet_world.hpp"
#include <map>
#include "chunks.hpp"
#include "Factories/VkMeshFactory.hpp"
#include "Materials/mesh_material.hpp"
#include "Factories/VkImageFactory.hpp"

class GPlanetApplication : public IGApplication
{

public:
	std::map<GEnums::EMouse, GEnums::EAction> mouseStates;
	std::map<GEnums::EKey, GEnums::EAction> keyStates;
	std::shared_ptr<RenderScope> Scope;

	std::shared_ptr<IMaterial> _debugMaterial;

	GEventListener engineListener;
	GPlanetWorld world;

	std::shared_ptr<GActor> _debugCube;
	const float DEFAULT_CAMERA_SPEED = 100.f;
	float camera_speed = DEFAULT_CAMERA_SPEED;

protected:
	void _wheelScroll(GEvents::ScrollDelta Event, void* Data);	
	void _mouseMove(GEvents::MousePosition Event, void* Data);
	void _mousePress(GEvents::MousePress Event, void* Data);
	void _keyPress(GEvents::KeyPress Event, void* Data);

protected:
	void _destroyVoxel();
	void _updateCamera(float Delta);
	void Update(float Delta) override;

private:
	std::map<GEnums::EKey, GEnums::EAction> lastAction = {};
	bool Released(GEnums::EKey key){
		bool r = lastAction[key] == GEnums::EAction::Press && keyStates[key] == GEnums::EAction::Release;
		lastAction[key] = keyStates[key];
		return r;
	}

public:
	GPlanetApplication();
	virtual ~GPlanetApplication();

	const IWorld& GetWorld() const override
	{
		return world;
	}
};