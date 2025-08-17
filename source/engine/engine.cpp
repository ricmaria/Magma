#include "engine.h"

#include <thread>

void MagmaEngine::init(Features features)
{
	std::bitset<4> bit_set(static_cast<size_t>(features) << 1);	// Shift left as the bitset starts at position 0, which is the value for None

	if (bit_set.test(static_cast<size_t>(Features::EC)))
	{
		m_entity_manager = std::make_unique<EC::EntityManager>();
		
		m_logger.log("Entity Manager initialized");
	}

	if (bit_set.test(static_cast<size_t>(Features::Test)))
	{
		m_logger.log("Test initialized");
	}

	m_sdl_manager.init(1700, 900);

	m_injector.register_one_type(&m_logger);

	m_renderer.init(m_sdl_manager.get_width(), m_sdl_manager.get_height(), m_sdl_manager.get_sdl_window());
	m_injector.register_one_type(&m_renderer);

	m_time_manager.init();
	m_injector.register_one_type(&m_time_manager);

	if (m_entity_manager)
	{
		m_entity_manager->init(&m_injector);
	}

	m_last_time_update = m_time_manager.get_elapsed_time();
}

void MagmaEngine::run()
{
	m_logger.log("MagmaEngine loop started.");

	auto process_sdl_event = std::bind(&MagmaEngine::process_sdl_event, this, std::placeholders::_1);
	auto update = std::bind(&MagmaEngine::update, this);

	m_sdl_manager.run(process_sdl_event, update);
}

void MagmaEngine::process_sdl_event(const SDL_Event* sdl_event)
{
	m_renderer.process_sdl_event(sdl_event);
}

bool MagmaEngine::update()
{
	float elapsed_time = m_time_manager.get_elapsed_time();
	float delta_time = elapsed_time - m_last_time_update;
	m_last_time_update = elapsed_time;

	if (m_entity_manager)
	{
		m_entity_manager->update(delta_time);
	}

	if (m_sdl_manager.is_window_visible())
	{
		m_renderer.draw();
	}
	else
	{
		// throttle the speed to avoid the endless spinning
		std::this_thread::sleep_for(std::chrono::milliseconds(100));
	}

	return true;
}

void MagmaEngine::cleanup()
{
	m_renderer.cleanup();

	m_sdl_manager.cleanup();
}