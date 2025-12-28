#pragma once

#include "render_object_component.h"

#include <string>

namespace EC
{
	class GltfMeshRenderComponent : public RenderObjectComponent
	{
		using ParentType = RenderObjectComponent;
	public:
		std::vector<TypeId> get_types() const override
		{
			static std::vector<TypeId> type_ids = register_type_and_get_types<GltfMeshRenderComponent, ParentType>();
			return type_ids;
		}

		const std::string& get_gltf_file_path() const { return m_gltf_file_path; }
		void set_gltf_file_path(const std::string& gltf_file_path);

	protected:
		bool is_valid_for_rendering() override;
		void add_to_renderer() override;
	private:

		std::string m_gltf_file_path;
	};
}