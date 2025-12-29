#include "gltf_mesh_loader.h"

#include "stb_image.h"
#include <iostream>

#include "initializers.h"
#include "types.h"
#include <glm/gtx/quaternion.hpp>

#include <fastgltf/glm_element_traits.hpp>
#include <fastgltf/parser.hpp>
#include <fastgltf/tools.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

namespace
{
	VkFilter extract_filter(fastgltf::Filter filter)
	{
		switch (filter)
		{
			// nearest samplers
		case fastgltf::Filter::Nearest:
		case fastgltf::Filter::NearestMipMapNearest:
		case fastgltf::Filter::NearestMipMapLinear:
			return VK_FILTER_NEAREST;

			// linear samplers
		case fastgltf::Filter::Linear:
		case fastgltf::Filter::LinearMipMapNearest:
		case fastgltf::Filter::LinearMipMapLinear:
		default:
			return VK_FILTER_LINEAR;
		}
	}

	VkSamplerMipmapMode extract_mipmap_mode(fastgltf::Filter filter)
	{
		switch (filter)
		{
		case fastgltf::Filter::NearestMipMapNearest:
		case fastgltf::Filter::LinearMipMapNearest:
			return VK_SAMPLER_MIPMAP_MODE_NEAREST;

		case fastgltf::Filter::NearestMipMapLinear:
		case fastgltf::Filter::LinearMipMapLinear:
		default:
			return VK_SAMPLER_MIPMAP_MODE_LINEAR;
		}
	}
}

std::optional<std::shared_ptr<GltfMesh>> GltfMeshLoader::load_gltf_mesh()
{
	assert(!file_path.empty());;
	assert(device);
	assert(buffer_allocator);
	assert(image_allocator);
	assert(build_material);
	assert(create_gpu_mesh);
	assert(white_image.image);
	assert(error_image.image);
	assert(default_sampler);

	mge::log("Loading glTF: {}", file_path);
	
	std::shared_ptr<GltfMesh> res_mesh_pointer = std::shared_ptr<GltfMesh>(new GltfMesh);

	res_mesh_pointer->m_device = device;
	res_mesh_pointer->m_buffer_allocator = buffer_allocator;
	res_mesh_pointer->m_image_allocator = image_allocator;
	res_mesh_pointer->m_error_image = error_image;	

	GltfMesh& res_mesh = *res_mesh_pointer.get();

	fastgltf::Parser parser{};

	constexpr auto gltf_options = fastgltf::Options::DontRequireValidAssetMember | fastgltf::Options::AllowDouble | fastgltf::Options::LoadGLBBuffers | fastgltf::Options::LoadExternalBuffers;
	// fastgltf::Options::LoadExternalImages;

	fastgltf::GltfDataBuffer data;

	const bool buffer_loaded = data.loadFromFile(file_path);

	if (!buffer_loaded)
	{
		mge::log_error("Failed to load glTF buffer for path: {}", file_path);
		return {};
	}

	fastgltf::Asset gltf_asset;

	std::filesystem::path path = file_path;

	fastgltf::GltfType type = fastgltf::determineGltfFileType(&data);
	if (type == fastgltf::GltfType::glTF)
	{
		auto load = parser.loadGLTF(&data, path.parent_path(), gltf_options);
		if (load)
		{
			gltf_asset = std::move(load.get());
		}
		else
		{
			mge::log_error("Failed to load glTF : {}", fastgltf::to_underlying(load.error()));
			return {};
		}
	}
	else if (type == fastgltf::GltfType::GLB)
	{
		auto load = parser.loadBinaryGLTF(&data, path.parent_path(), gltf_options);
		if (load)
		{
			gltf_asset = std::move(load.get());
		}
		else
		{
			mge::log_error("Failed to load glTF: {}", fastgltf::to_underlying(load.error()));
			return {};
		}
	}
	else
	{
		mge::log_error("Failed to determine glTF container.");
		return {};
	}

	// we can estimate the descriptors we will need accurately
	std::vector<DescriptorAllocator::PoolSizeRatio> sizes = {
		{ VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 3 },
		{ VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 3 },
		{ VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1 } };

	res_mesh.m_descriptor_pool.init(device, static_cast<uint32_t>(gltf_asset.materials.size()), sizes);

	// load samplers

	for (fastgltf::Sampler& gltf_sampler : gltf_asset.samplers)
	{
		VkSamplerCreateInfo sampler_create_info = { .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO, .pNext = nullptr };
		sampler_create_info.maxLod = VK_LOD_CLAMP_NONE;
		sampler_create_info.minLod = 0;

		sampler_create_info.magFilter = extract_filter(gltf_sampler.magFilter.value_or(fastgltf::Filter::Nearest));
		sampler_create_info.minFilter = extract_filter(gltf_sampler.minFilter.value_or(fastgltf::Filter::Nearest));

		sampler_create_info.mipmapMode = extract_mipmap_mode(gltf_sampler.minFilter.value_or(fastgltf::Filter::Nearest));

		VkSampler vulkan_sampler;
		vkCreateSampler(device, &sampler_create_info, nullptr, &vulkan_sampler);

		res_mesh.m_samplers.push_back(vulkan_sampler);
	}

	// temporal arrays for all the objects to use while creating the GLTF data
	std::vector<std::shared_ptr<MeshAsset>> mesh_assets;
	std::vector<std::shared_ptr<Node>> nodes;
	std::vector<AllocatedImage> images;
	std::vector<std::shared_ptr<MaterialInstance>> material_instances;

	// load textures

// load all textures
	for (fastgltf::Image& gltf_image : gltf_asset.images)
	{
		std::string name;
		
		if (!gltf_image.name.empty())
		{
			name = gltf_image.name;
		}
		else if (std::holds_alternative<fastgltf::sources::URI>(gltf_image.data))
		{
			fastgltf::sources::URI uri = std::get<fastgltf::sources::URI>(gltf_image.data);

			name = uri.uri.string();
		}

		if (name.empty())
		{
			mge::log_warning("glTF failed to load texture because it has no name or path");
			continue;
		}
		
		std::optional<AllocatedImage> image = load_image(path.parent_path(), image_allocator, gltf_asset, gltf_image);

		if (image.has_value())
		{
			images.push_back(*image);
			res_mesh.m_name_to_image[std::string(name)] = *image;
		}
		else
		{
			// we failed to load, so lets give the slot a default white texture to not
			// completely break loading
			images.push_back(error_image);
			mge::log_warning("glTF failed to load texture {}", name);
		}
	}

	// load materials

// create buffer to hold the material data
	res_mesh.m_material_data_buffer = buffer_allocator.create_buffer(sizeof(MetallicRoughnessMaterial::MaterialConstants) * gltf_asset.materials.size(),
		VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, VMA_MEMORY_USAGE_CPU_TO_GPU);

	int data_index = 0;

	MetallicRoughnessMaterial::MaterialConstants* scene_material_constants = (MetallicRoughnessMaterial::MaterialConstants*)res_mesh.m_material_data_buffer.info.pMappedData;

	for (fastgltf::Material& gltf_material : gltf_asset.materials)
	{
		std::shared_ptr<MaterialInstance> material_instance = std::make_shared<MaterialInstance>();
		material_instances.push_back(material_instance);
		res_mesh.m_name_to_material_instance[gltf_material.name.c_str()] = material_instance;

		MetallicRoughnessMaterial::MaterialConstants constants;
		constants.color_factors.x = gltf_material.pbrData.baseColorFactor[0];
		constants.color_factors.y = gltf_material.pbrData.baseColorFactor[1];
		constants.color_factors.z = gltf_material.pbrData.baseColorFactor[2];
		constants.color_factors.w = gltf_material.pbrData.baseColorFactor[3];

		constants.metal_rough_factors.x = gltf_material.pbrData.metallicFactor;
		constants.metal_rough_factors.y = gltf_material.pbrData.roughnessFactor;
		// write material parameters to buffer
		scene_material_constants[data_index] = constants;

		MaterialPassType pass_type = MaterialPassType::MainColor;
		if (gltf_material.alphaMode == fastgltf::AlphaMode::Blend)
		{
			pass_type = MaterialPassType::Transparent;
		}

		MetallicRoughnessMaterial::MaterialResources material_resources;
		// default the material textures
		material_resources.color_image = white_image;
		material_resources.color_sampler = default_sampler;
		material_resources.metal_rough_image = white_image;
		material_resources.metal_rough_sampler = default_sampler;

		// set the uniform buffer for the material data
		material_resources.data_buffer = res_mesh.m_material_data_buffer.buffer;
		material_resources.data_buffer_offset = data_index * sizeof(MetallicRoughnessMaterial::MaterialConstants);
		// grab textures from gltf file
		if (gltf_material.pbrData.baseColorTexture.has_value())
		{
			const size_t image_index = gltf_asset.textures[gltf_material.pbrData.baseColorTexture.value().textureIndex].imageIndex.value();
			
			material_resources.color_image = images[image_index];
			
			const auto sampler_index = gltf_asset.textures[gltf_material.pbrData.baseColorTexture.value().textureIndex].samplerIndex;

			if (sampler_index.has_value())
			{
				material_resources.color_sampler = res_mesh.m_samplers[sampler_index.value()];
			}
			else
			{
				material_resources.color_sampler = default_sampler;
			}
		}
		// build material
		*material_instance = build_material(device, pass_type, material_resources, res_mesh.m_descriptor_pool);

		data_index++;
	}

	// load meshes

// use the same vectors for all meshes so that the memory doesnt reallocate as often
	std::vector<uint32_t> indices;
	std::vector<Vertex> vertices;

	for (fastgltf::Mesh& gltf_mesh : gltf_asset.meshes)
	{
		std::shared_ptr<MeshAsset> mesh_asset = std::make_shared<MeshAsset>();
		mesh_assets.push_back(mesh_asset);
		res_mesh.m_name_to_mesh[gltf_mesh.name.c_str()] = mesh_asset;
		mesh_asset->name = gltf_mesh.name;

		// clear the mesh arrays each mesh, we dont want to merge them by error
		indices.clear();
		vertices.clear();

		for (auto&& gltf_primitive : gltf_mesh.primitives)
		{
			GeoSurface surface;
			surface.start_index = (uint32_t)indices.size();
			surface.index_count = (uint32_t)gltf_asset.accessors[gltf_primitive.indicesAccessor.value()].count;

			const size_t initial_vertex_count = vertices.size();

			// load indexes
			{
				fastgltf::Accessor& indices_gltf_accessor = gltf_asset.accessors[gltf_primitive.indicesAccessor.value()];
				indices.reserve(indices.size() + indices_gltf_accessor.count);

				fastgltf::iterateAccessor<std::uint32_t>(gltf_asset, indices_gltf_accessor,
					[&](std::uint32_t idx) {
						indices.push_back(idx + static_cast<std::uint32_t>(initial_vertex_count));
					});
			}

			// load vertex positions
			{
				fastgltf::Accessor& position_gltf_accessor = gltf_asset.accessors[gltf_primitive.findAttribute("POSITION")->second];
				vertices.resize(vertices.size() + position_gltf_accessor.count);

				fastgltf::iterateAccessorWithIndex<glm::vec3>(gltf_asset, position_gltf_accessor,
					[&](glm::vec3 position, size_t index) {	// index is the local GLTF index in the vertices array, not the mesh index
						Vertex vertex;
						vertex.position = position;
						vertex.normal = { 1, 0, 0 };
						vertex.color = glm::vec4{ 1.f };
						vertex.uv_x = 0;
						vertex.uv_y = 0;
						vertices[initial_vertex_count + index] = vertex;
					});
			}

			// load vertex normals
			auto normal_gltf_attribute = gltf_primitive.findAttribute("NORMAL");
			if (normal_gltf_attribute != gltf_primitive.attributes.end())
			{
				fastgltf::iterateAccessorWithIndex<glm::vec3>(gltf_asset, gltf_asset.accessors[(*normal_gltf_attribute).second],
					[&](glm::vec3 normal, size_t index) {
						vertices[initial_vertex_count + index].normal = normal;
					});
			}

			// load UVs
			auto uv_gltf_attribute = gltf_primitive.findAttribute("TEXCOORD_0");
			if (uv_gltf_attribute != gltf_primitive.attributes.end())
			{
				fastgltf::iterateAccessorWithIndex<glm::vec2>(gltf_asset, gltf_asset.accessors[(*uv_gltf_attribute).second],
					[&](glm::vec2 uv, size_t index) {
						vertices[initial_vertex_count + index].uv_x = uv.x;
						vertices[initial_vertex_count + index].uv_y = uv.y;
					});
			}

			// load vertex colors
			auto color_gltf_attribute = gltf_primitive.findAttribute("COLOR_0");
			if (color_gltf_attribute != gltf_primitive.attributes.end())
			{
				fastgltf::iterateAccessorWithIndex<glm::vec4>(gltf_asset, gltf_asset.accessors[(*color_gltf_attribute).second],
					[&](glm::vec4 color, size_t index) {
						vertices[initial_vertex_count + index].color = color;
					});
			}

			// load material
			if (gltf_primitive.materialIndex.has_value())
			{
				surface.material_instance = material_instances[gltf_primitive.materialIndex.value()];
			}
			else
			{
				surface.material_instance = material_instances[0];
			}

			// compute bounds
			// loop the vertices of this surface, find min/max bounds
			glm::vec3 min_pos = vertices[initial_vertex_count].position;
			glm::vec3 max_pos = vertices[initial_vertex_count].position;

			for (size_t i = initial_vertex_count; i < vertices.size(); i++)
			{
				min_pos = glm::min(min_pos, vertices[i].position);
				max_pos = glm::max(max_pos, vertices[i].position);
			}
			// calculate origin and extents from the min/max, use extent lenght for radius
			surface.bounds.origin = (max_pos + min_pos) / 2.f;
			surface.bounds.extents = (max_pos - min_pos) / 2.f;
			surface.bounds.sphere_radius = glm::length(surface.bounds.extents);

			mesh_asset->geo_surfaces.push_back(surface);
		}

		mesh_asset->gpu_mesh_buffers = create_gpu_mesh(indices, vertices);
	}

	// load all nodes and their meshes

	for (fastgltf::Node& gltf_node : gltf_asset.nodes)
	{
		std::shared_ptr<Node> node;

		// find if the node has a mesh, and if it does hook it to the mesh pointer and allocate it with the meshnode class
		if (gltf_node.meshIndex.has_value())
		{
			node = std::make_shared<MeshNode>();
			static_cast<MeshNode*>(node.get())->mesh = mesh_assets[*gltf_node.meshIndex];
		}
		else
		{
			node = std::make_shared<Node>();
		}

		nodes.push_back(node);

		res_mesh.m_DEBUG_name_to_node[gltf_node.name.c_str()] = node;

		std::visit(fastgltf::visitor
			{
				[&](fastgltf::Node::TransformMatrix gltf_matrix)
				{
					memcpy(&node->local_transform, gltf_matrix.data(), sizeof(gltf_matrix));
				},
				[&](fastgltf::Node::TRS gltf_transform)
				{
					glm::vec3 translation(gltf_transform.translation[0], gltf_transform.translation[1], gltf_transform.translation[2]);
					glm::quat rotation(gltf_transform.rotation[3], gltf_transform.rotation[0], gltf_transform.rotation[1], gltf_transform.rotation[2]);
					glm::vec3 scale(gltf_transform.scale[0], gltf_transform.scale[1], gltf_transform.scale[2]);

					glm::mat4 translation_matrix = glm::translate(glm::mat4(1.f), translation);
					glm::mat4 rotation_matrix = glm::toMat4(rotation);
					glm::mat4 scale_matrix = glm::scale(glm::mat4(1.f), scale);

					node->local_transform = translation_matrix * rotation_matrix * scale_matrix;
				}
			},
			gltf_node.transform);
	}

	// nodes hierarchy

	for (int i = 0; i < gltf_asset.nodes.size(); i++)
	{
		fastgltf::Node& gltf_node = gltf_asset.nodes[i];
		std::shared_ptr<Node>& node = nodes[i];

		for (auto& gltf_child_index : gltf_node.children)
		{
			node->children.push_back(nodes[gltf_child_index]);
			nodes[gltf_child_index]->parent = node;
		}
	}

	// find the top nodes, with no parents
	for (auto& node : nodes)
	{
		if (node->parent.lock() == nullptr)
		{
			res_mesh.m_top_nodes.push_back(node);
			node->update_world_transform_recursive(glm::mat4{ 1.f });
		}
	}
	return res_mesh_pointer;
}

std::optional<AllocatedImage> GltfMeshLoader::load_image(const std::filesystem::path& parent_path, ImageAllocator image_allocator, fastgltf::Asset & asset, fastgltf::Image & image)
{
	AllocatedImage res_image{};

	int width, height, num_channels;

	std::visit(
		fastgltf::visitor{
			[](auto& arg) {},
			[&](fastgltf::sources::URI& file_path)
			{
				assert(file_path.fileByteOffset == 0); // We don't support offsets with stbi.
				assert(file_path.uri.isLocalPath()); // We're only capable of loading
				// local files.

				const std::string file_path_as_string(file_path.uri.path().begin(), file_path.uri.path().end());
				
				std::filesystem::path full_path = parent_path;
				full_path.append(file_path_as_string);

				const std::string full_path_as_string = full_path.generic_string();

				unsigned char* data = stbi_load(full_path_as_string.c_str(), &width, &height, &num_channels, 4);
				if (data)
				{
					VkExtent3D image_size;
					image_size.width = width;
					image_size.height = height;
					image_size.depth = 1;

					res_image = image_allocator.create_image(data, image_size, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT, true);

					stbi_image_free(data);
				}
			},
			[&](fastgltf::sources::Vector& vector)
			{
				unsigned char* data = stbi_load_from_memory(vector.bytes.data(), static_cast<int>(vector.bytes.size()),
					&width, &height, &num_channels, 4);
				if (data)
				{
					VkExtent3D image_size;
					image_size.width = width;
					image_size.height = height;
					image_size.depth = 1;

					res_image = image_allocator.create_image(data, image_size, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT, true);

					stbi_image_free(data);
				}
			},
			[&](fastgltf::sources::BufferView& view)
			{
				auto& buffer_view = asset.bufferViews[view.bufferViewIndex];
				auto& buffer = asset.buffers[buffer_view.bufferIndex];

				std::visit(fastgltf::visitor
				{ // We only care about VectorWithMime here, because we
					// specify LoadExternalBuffers, meaning all buffers
					// are already loaded into a vector.
					[](auto& arg) {},
					[&](fastgltf::sources::Vector& vector)
					{
						unsigned char* data = stbi_load_from_memory(vector.bytes.data() + buffer_view.byteOffset, static_cast<int>(buffer_view.byteLength),
							&width, &height, &num_channels, 4);
						if (data)
						{
							VkExtent3D image_size;
							image_size.width = width;
							image_size.height = height;
							image_size.depth = 1;

							res_image = image_allocator.create_image(data, image_size, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT, true);

							stbi_image_free(data);
						}
					}
				},
				buffer.data);
			},
		},
		image.data);

	// if any of the attempts to load the data failed, we havent written the image
	// so handle is null
	if (res_image.image == VK_NULL_HANDLE)
	{
		return {};
	}
	else
	{
		return res_image;
	}
}