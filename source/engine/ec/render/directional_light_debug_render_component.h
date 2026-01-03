#pragma once

#include "directional_light_render_component.h"

#include "render_object_component.h"

#include <string>

namespace EC
{
	class DirectionaLightDebugComponent : public RenderObjectComponent
	{
		using ParentType = RenderObjectComponent;
	public:
		std::vector<TypeId> get_types() const override
		{
			static std::vector<TypeId> type_ids = register_type_and_get_types<DirectionaLightDebugComponent, ParentType>();
			return type_ids;
		}

	protected:
		void update(float delta_time) override;

		void add_to_renderer() override;
	private:

		const std::string m_mesh_name = "sun";

		glm::vec3 m_last_direction = {0, 0, 0};
	};
}