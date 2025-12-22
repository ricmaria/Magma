#pragma once

#include "types.h"

class DescriptorSetLayoutBuilder
{
public:
	void add_binding(uint32_t binding, VkDescriptorType type);
	void clear();
	VkDescriptorSetLayout build_descriptor_set_layout(VkDevice device, VkShaderStageFlags shader_stages, void* next = nullptr, VkDescriptorSetLayoutCreateFlags flags = 0);

private:
	std::vector<VkDescriptorSetLayoutBinding> m_bindings;
};

class DescriptorAllocator
{
public:
	struct PoolSizeRatio
	{
		VkDescriptorType type;
		float ratio;	//this can be any positive number, as it will be divided by the total
	};
		
	void init(VkDevice device, uint32_t initial_total_descriptors_count, std::span<PoolSizeRatio> pool_ratios);
	void clear_pools(VkDevice device);
	void destroy_pools(VkDevice device);

	VkDescriptorSet allocate(VkDevice device, VkDescriptorSetLayout layout, void* pNext = nullptr);
private:
	VkDescriptorPool get_pool(VkDevice device);
		//total_descriptors_count is the total number of descriptor (sets) that the pool can allocate
		//this number can be composed of one or more blocks, each block of a different type (like image, buffer, etc.)
		//the number of descriptor (sets) for each block is specified as the ratio of the total number, with the parameter pool_ratios
		//this allows us to create pools of different sizes, but with the same distribution of descriptor types
	VkDescriptorPool create_pool(VkDevice device, uint32_t total_descriptors_count, std::span<PoolSizeRatio> pool_ratios);

	std::vector<PoolSizeRatio> m_ratios;
	std::vector<VkDescriptorPool> m_full_pools;
	std::vector<VkDescriptorPool> m_ready_pools;
	uint32_t m_total_descriptors_count_per_pool;
};

class DescriptorSetWriter
{
public:
	void add_image_write(int binding, VkImageView image, VkSampler sampler, VkImageLayout layout, VkDescriptorType type);
	void add_buffer_write(int binding, VkBuffer buffer, size_t size, size_t offset, VkDescriptorType type);

	void write_descriptor_set(VkDevice device, VkDescriptorSet set);
	void clear();

private:
	std::deque<VkDescriptorImageInfo> m_image_infos;
	std::deque<VkDescriptorBufferInfo> m_buffer_infos;
	std::vector<VkWriteDescriptorSet> m_writes;
};