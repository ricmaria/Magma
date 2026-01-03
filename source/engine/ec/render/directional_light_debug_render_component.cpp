#include "directional_light_debug_render_component.h"

using namespace EC;

void DirectionaLightDebugComponent::update(float delta_time)
{
	ParentType::update(delta_time);

	glm::vec3 y_axis = glm::normalize(m_renderer->get_directional_light_direction());

	if (y_axis == m_last_direction)
	{
		return;
	}

	m_last_direction = y_axis;

	glm::vec3 x_axis;
	glm::vec3 z_axis;
	
	constexpr glm::vec3 up = glm::vec3{ 0, 1, 0 };

	if (y_axis != up)
	{
		x_axis = glm::normalize(glm::cross(y_axis, up));
		z_axis = glm::normalize(glm::cross(x_axis, y_axis));
	}
	else
	{
		constexpr glm::vec3 right = glm::vec3{ 1, 0, 0 };

		x_axis = glm::normalize(glm::cross(y_axis, right));
		z_axis = glm::normalize(glm::cross(x_axis, y_axis));
	}

	glm::mat3x3 axes_matrix;

	axes_matrix[0] = x_axis;
	axes_matrix[1] = y_axis;
	axes_matrix[2] = z_axis;

	glm::quat rotation_quat = glm::quat_cast(axes_matrix);

	m_transform_component->get_transform().rotation = glm::eulerAngles(rotation_quat);
}

void EC::DirectionaLightDebugComponent::add_to_renderer()
{
	m_render_object_id = m_renderer->add_predefined_mesh_render_object(m_mesh_name, m_transform_component->get_transform().get_matrix());
}