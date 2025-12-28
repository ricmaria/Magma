#pragma once

#include "render_object_component.h"

#include <string>

namespace EC
{
	class PredefinedMeshRenderComponent : public RenderObjectComponent
	{
		using ParentType = RenderObjectComponent;
	public:
		std::vector<TypeId> get_types() const override
		{
			static std::vector<TypeId> type_ids = register_type_and_get_types<RenderObjectComponent, ParentType>();
			return type_ids;
		}

		const std::string& get_mesh_name() const { return m_mesh_name; }
		void set_mesh_name(const std::string& mesh_name);

	protected:
		bool is_valid_for_rendering() override;
		void add_to_renderer() override;
	private:

		std::string m_mesh_name;
	};
}