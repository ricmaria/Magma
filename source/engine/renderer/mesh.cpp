#include "mesh.h"

void MeshNode::add_to_render_context(const glm::mat4& top_matrix, RenderContext& context)
{
	glm::mat4 node_matrix = top_matrix * world_transform;

	for (auto& geo_surface : mesh->geo_surfaces)
	{
		GpuRenderObject gpu_render_object;
		gpu_render_object.index_count = geo_surface.index_count;
		gpu_render_object.start_index = geo_surface.start_index;
		gpu_render_object.index_buffer = mesh->gpu_mesh_buffers.index_buffer.buffer;
		gpu_render_object.material_instance = geo_surface.material_instance.get();
		gpu_render_object.bounds = geo_surface.bounds;
		gpu_render_object.transform = node_matrix;
		gpu_render_object.vertex_buffer_address = mesh->gpu_mesh_buffers.vertex_buffer_address;

		if (geo_surface.material_instance->pass_type == MaterialPassType::Transparent)
		{
			context.transparent_surfaces.push_back(gpu_render_object);
		}
		else
		{
			context.opaque_surfaces.push_back(gpu_render_object);
		}
	}

	// this will recurse down on the children
	Node::add_to_render_context(top_matrix, context);
}