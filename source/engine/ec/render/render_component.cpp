#include "render_component.h"

#include "ec/transform_component.h"
#include "renderer/renderer.h"

using namespace EC;

void EC::RenderComponent::on_sibling_component_added(Component* sibling)
{
	ParentType::on_sibling_component_added(sibling);

	if (!is_on_renderer() && is_valid_for_rendering())
	{
		add_to_renderer();
	}
}

void EC::RenderComponent::on_sibling_component_removed(Component* sibling)
{
	ParentType::on_sibling_component_removed(sibling);

	if (is_on_renderer() && !is_valid_for_rendering())
	{
		remove_from_renderer();
	}
}

void RenderComponent::on_being_removed()
{
	remove_from_renderer();

	ParentType::on_being_removed();
}

bool RenderComponent::is_valid_for_rendering()
{
	return m_renderer != nullptr;
}

void RenderComponent::reset_on_render()
{
	if (is_on_renderer())
	{
		remove_from_renderer();
	}

	if (is_valid_for_rendering())
	{
		add_to_renderer();
	}
}