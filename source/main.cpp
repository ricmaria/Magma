#define SDL_MAIN_HANDLED

#include <engine.h>

#include <ec/mouse_keyboard_input_component.h>
#include <ec/transform_component.h>
#include <ec/render/camera_component.h>
#include <ec/render/gltf_mesh_render_component.h>
#include <ec/render/predefined_mesh_render_component.h>
#include <ec/render/directional_light_render_component.h>
#include <ec/render/directional_light_debug_render_component.h>
#include <ec/first_person_controller_component.h>

#include <core/delegate.h>

#include <iostream>

#include "core/injectee.h"

int main(int argc, char* argv[])
{
	MagmaEngine engine;

	engine.init(MagmaEngine::Features::EC);
	
	EC::EntityManager* entity_manager = engine.get_ec_entity_manager();

	EC::Entity* player_entity = entity_manager->create_entity();

	player_entity->add_component<EC::MouseKeyboardInputComponent>();
	player_entity->add_component<EC::FirstPersonControllerComponent>();
	player_entity->add_component<EC::CameraComponent>();
	auto player_transform_component = player_entity->add_component<EC::TransformComponent>();

	player_transform_component->get_transform().position = { 0.f, 0.f, 5.f };

	EC::Entity* gltf_structure_entity = entity_manager->create_entity();
	auto gltf_structure_transform_component = gltf_structure_entity->add_component<EC::TransformComponent>();
	auto gltf_structure_mesh_component = gltf_structure_entity->add_component<EC::GltfMeshRenderComponent>();
	gltf_structure_mesh_component->set_gltf_file_path("..\\assets\\structure.glb");
	//gltf_structure_mesh_component->set_gltf_file_path("..\\assets\\sponza\\sponza.gltf");

	EC::Entity* directional_light_entity = entity_manager->create_entity();
	auto directional_light_component = directional_light_entity->add_component<EC::DirectionaLightRenderComponent>();
	directional_light_component->set_direction({ 1, -1, 1 });
	
	EC::Entity* directional_light_debug_entity = entity_manager->create_entity();
	auto directional_light_debug_component = directional_light_debug_entity->add_component<EC::DirectionaLightDebugComponent>();
	auto directional_light_debug_transform_component = directional_light_debug_entity->add_component<EC::TransformComponent>();
	directional_light_debug_transform_component->get_transform().position = { 0, 3, 0 };

	EC::Entity* gizmo_entity = entity_manager->create_entity();
	auto gizmo_transform_component = gizmo_entity->add_component<EC::TransformComponent>();
	gizmo_transform_component->get_transform().position = { 0, 1, 0 };
	auto gizmo_mesh_component = gizmo_entity->add_component<EC::PredefinedMeshRenderComponent>();
	gizmo_mesh_component->set_mesh_name("gizmo");

	EC::Entity* box_entity = entity_manager->create_entity();
	auto box_transform_component = box_entity->add_component<EC::TransformComponent>();
	box_transform_component->get_transform().position = { 0, 0 ,0 }; 
	auto box_mesh_component = box_entity->add_component<EC::PredefinedMeshRenderComponent>();
	box_mesh_component->set_mesh_name("box");

	//EC::Entity* monkey_entity = entity_manager->create_entity();

	//auto monkey_mesh_component = EC::Entity::create_component<EC::MeshRenderComponent>();
	//monkey_mesh_component->set_mesh_name("monkey");
	//monkey_mesh_component->set_material_name("defaultmesh");
	//monkey_mesh_component->_temp_transform = glm::mat4{ 1.0f };

	//monkey_entity->add_component(std::move(monkey_mesh_component));

	//EC::Entity* sphere_entity = entity_manager->create_entity();

	//auto sphere_mesh_component = EC::Entity::create_component<EC::MeshRenderComponent>();
	//sphere_mesh_component->set_mesh_name("sphere");
	//sphere_mesh_component->set_material_name("coloredmesh");
	//sphere_mesh_component->_temp_transform = glm::mat4{ 1.0f };

	//sphere_entity->add_component(std::move(sphere_mesh_component));

	//EC::Entity* pyramid_entity = entity_manager->create_entity();

	//auto pyramid_mesh_component = EC::Entity::create_component<EC::MeshRenderComponent>();
	//pyramid_mesh_component->set_mesh_name("pyramid");
	//pyramid_mesh_component->set_material_name("coloredmesh");
	//pyramid_mesh_component->_temp_transform = glm::mat4{ 1.0f };  // glm::rotate(glm::pi<float>(), glm::vec3{ 0.0f, 0.0f, 1.0f });

	//pyramid_entity->add_component(std::move(pyramid_mesh_component));

	//EC::Entity* box_entity = entity_manager->create_entity();

	//auto box_mesh_component = EC::Entity::create_component<EC::MeshRenderComponent>();
	//box_mesh_component->set_mesh_name("box");
	//box_mesh_component->set_material_name("coloredmesh");
	//box_mesh_component->_temp_transform = glm::mat4{ 1.0f };  // glm::rotate(glm::pi<float>(), glm::vec3{ 0.0f, 0.0f, 1.0f });

	//box_entity->add_component(std::move(box_mesh_component));

	//EC::Entity* arrow_entity = entity_manager->create_entity();

	//auto arrow_mesh_component = EC::Entity::create_component<EC::MeshRenderComponent>();
	//arrow_mesh_component->set_mesh_name("arrow");
	//arrow_mesh_component->set_material_name("coloredmesh");
	//arrow_mesh_component->_temp_transform = glm::mat4{ 1.0f };  // glm::rotate(glm::pi<float>(), glm::vec3{ 0.0f, 0.0f, 1.0f });

	//arrow_entity->add_component(std::move(arrow_mesh_component));

	//EC::Entity* empire_entity = entity_manager->create_entity();

	//auto empire_mesh_component = EC::Entity::create_component<EC::MeshRenderComponent>();
	//empire_mesh_component->set_mesh_name("empire");
	//empire_mesh_component->set_material_name("texturedmesh");
	//empire_mesh_component->_temp_transform = glm::translate(glm::vec3{ 5,-10,0 });

	//empire_entity->add_component(std::move(empire_mesh_component));

	//EC::Entity* triangles_entity = entity_manager->create_entity();

	//for (int x = -20; x <= 20; x++)
	//{
	//	for (int y = -20; y <= 20; y++)
	//	{
	//		auto triangle_mesh_component = EC::Entity::create_component<EC::MeshRenderComponent>();
	//		triangle_mesh_component->set_mesh_name("triangle");
	//		triangle_mesh_component->set_material_name("defaultmesh");
	//		glm::mat4 translation = glm::translate(glm::mat4{ 1.0 }, glm::vec3(x, 0, y));
	//		glm::mat4 scale = glm::scale(glm::mat4{ 1.0 }, glm::vec3(0.2, 0.2, 0.2));
	//		triangle_mesh_component->_temp_transform = translation * scale;

	//		triangles_entity->add_component(std::move(triangle_mesh_component));
	//	}
	//}

	engine.run();

	engine.cleanup();

	return 0;
}