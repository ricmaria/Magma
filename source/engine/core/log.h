#pragma once

#include <SDL.h>
#include <glm/glm.hpp>

#include <format>

template <>
struct std::formatter<glm::vec3> : std::formatter<std::string>
{
	auto format(glm::vec3 v, std::format_context& ctx) const
	{
		return formatter<std::string>::format(std::format("x {} y {} z {}", v.x, v.y, v.z), ctx);
	}
};

namespace mge
{
	namespace internal
	{
		// Don't use. This is reserved for implementation.
		template<typename... Args>
		void log_sdl_message(SDL_LogPriority priority, std::string_view format, const Args&... args)
		{
			std::string message = std::vformat(format, std::make_format_args(args...));

			SDL_LogMessage(SDL_LOG_CATEGORY_APPLICATION, priority, message.c_str());
		}
	}

	template<typename... Args>
	void log(std::string_view format, const Args&... args)
	{
		internal::log_sdl_message(SDL_LOG_PRIORITY_INFO, format, args...);
	}

	template<typename... Args>
	void log_warning(std::string_view format, const Args&... args)
	{
		internal::log_sdl_message(SDL_LOG_PRIORITY_WARN, format, args...);
	}

	template<typename... Args>
	void log_error(std::string_view format, const Args&... args)
	{
		internal::log_sdl_message(SDL_LOG_PRIORITY_ERROR, format, args...);
	}
};