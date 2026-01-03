#pragma once

#include <glm/glm.hpp>

namespace color
{
	constexpr glm::vec4 white = { 1.0f, 1.0f, 1.0f, 1.0f };
	constexpr glm::vec4 black = { 0.0f, 0.0f, 0.0f, 1.0f };

	constexpr glm::vec4 red = { 1.0f, 0.0f, 0.0f, 1.0f };
	constexpr glm::vec4 green = { 0.0f, 1.0f, 0.0f, 1.0f };
	constexpr glm::vec4 blue = { 0.0f, 0.0f, 1.0f, 1.0f };
	
	constexpr glm::vec4 cyan = { 0.0f, 1.0f, 1.0f, 1.0f };
	constexpr glm::vec4 magenta = { 1.0f, 0.0f, 1.0f, 1.0f };
	constexpr glm::vec4 yellow = { 1.0f, 1.0f, 0.0f, 1.0f };

	constexpr glm::vec4 light_grey = { 0.8f, 0.8f, 0.8f, 1.0f };
	constexpr glm::vec4 grey = { 0.5f, 0.5f, 0.5f, 1.0f };
	constexpr glm::vec4 dark_grey = { 0.2f, 0.2f, 0.2f, 1.0f };
}