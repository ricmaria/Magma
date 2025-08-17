#pragma once

#include "core/injector.h"
#include "core/logger.h"
#include "core/time_manager.h"
#include "core/magma_sdl_manager.h"
#include "ec/entity_manager.h"
#include "renderer/renderer.h"
#include <bitset>

class MagmaEngine
{
public:
	enum class Features : char
	{
		None = 0,
		EC = 1,
		Test = 2
	};

	void init(Features features = Features::None);
	void run();
	void cleanup();

	inline Renderer * get_renderer() { return &m_renderer; }
	inline TimeManager * get_time_manager() { return &m_time_manager; }
	inline EC::EntityManager* get_ec_entity_manager() { return m_entity_manager.get(); }

private:

	void process_sdl_event(const SDL_Event* sdl_event);
	bool update();

	InjectorRegister m_injector;
	SDLManager m_sdl_manager;
	Renderer m_renderer;
	TimeManager m_time_manager;
	Logger m_logger;
	std::unique_ptr<EC::EntityManager> m_entity_manager;

	float m_last_time_update;
};

inline MagmaEngine::Features operator|(MagmaEngine::Features a, MagmaEngine::Features b)
{
	return static_cast<MagmaEngine::Features>(static_cast<char>(a) | static_cast<char>(b));
};

inline MagmaEngine::Features operator&(MagmaEngine::Features a, MagmaEngine::Features b)
{
	return static_cast<MagmaEngine::Features>(static_cast<char>(a) & static_cast<char>(b));
}