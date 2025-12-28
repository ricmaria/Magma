#include "gltf_mesh.h"

void GltfMesh::add_to_render_context(const glm::mat4& topMatrix, RenderContext& ctx)
{
	// create renderables from the scenenodes
	for (auto& top_node : m_top_nodes)
	{
		top_node->add_to_render_context(topMatrix, ctx);
	}
}

void GltfMesh::clear_all()
{
	m_descriptor_pool.destroy_pools(m_device);
	m_buffer_allocator.destroy_buffer(m_material_data_buffer);

	for (auto& [name, mesh] : m_name_to_mesh)
	{
		m_buffer_allocator.destroy_buffer(mesh->gpu_mesh_buffers.index_buffer);
		m_buffer_allocator.destroy_buffer(mesh->gpu_mesh_buffers.vertex_buffer);
	}

	for (auto& [name, image] : m_name_to_image)
	{
		if (image.image == m_error_image.image)
		{
			//dont destroy the default images
			continue;
		}
		m_image_allocator.destroy_image(image);
	}

	for (auto& sampler : m_samplers)
	{
		vkDestroySampler(m_device, sampler, nullptr);
	}
}