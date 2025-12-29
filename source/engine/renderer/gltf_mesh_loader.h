#pragma once

#include "gltf_mesh.h"

namespace fastgltf
{
	class Asset;
	struct Image;
}

class GltfMeshLoader
{
public:

	using BuildMaterial = std::function<MaterialInstance(VkDevice, MaterialPassType, const MetallicRoughnessMaterial::MaterialResources&, DescriptorAllocator&)>;
	using CreateGpuMesh = std::function<GpuMeshBuffers(std::span<uint32_t> indices, std::span<Vertex> vertices)>;

	std::string_view file_path;
	VkDevice device;
	BufferAllocator buffer_allocator;
	ImageAllocator image_allocator;
	BuildMaterial build_material;
	CreateGpuMesh create_gpu_mesh;
	AllocatedImage white_image;
	AllocatedImage error_image;
	VkSampler default_sampler;

	std::optional<std::shared_ptr<GltfMesh>> load_gltf_mesh();

private:
	static std::optional<AllocatedImage> load_image(const std::filesystem::path& parent_path, ImageAllocator image_allocator, fastgltf::Asset& asset, fastgltf::Image& image);
	
};