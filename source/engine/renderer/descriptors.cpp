#include "descriptors.h"

void DescriptorSetLayoutBuilder::add_binding(uint32_t binding, VkDescriptorType type)
{
	VkDescriptorSetLayoutBinding newBinding{};
	newBinding.binding = binding;
	newBinding.descriptorCount = 1;
	newBinding.descriptorType = type;

	m_bindings.push_back(newBinding);
}

void DescriptorSetLayoutBuilder::clear()
{
	m_bindings.clear();
}

VkDescriptorSetLayout DescriptorSetLayoutBuilder::build_descriptor_set_layout(VkDevice device, VkShaderStageFlags shader_stages, void* next, VkDescriptorSetLayoutCreateFlags flags)
{
	std::vector<VkDescriptorSetLayoutBinding> local_bindings = m_bindings;

	for (auto& binding : local_bindings)
	{
		binding.stageFlags |= shader_stages;
	}

	VkDescriptorSetLayoutCreateInfo info = { .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
	info.pNext = next;

	info.pBindings = local_bindings.data();
	info.bindingCount = (uint32_t)local_bindings.size();
	info.flags = flags;

	VkDescriptorSetLayout descriptor_set_layout;
	VK_CHECK(vkCreateDescriptorSetLayout(device, &info, nullptr, &descriptor_set_layout));

	return descriptor_set_layout;
}

VkDescriptorPool DescriptorAllocator::get_pool(VkDevice device)
{
	VkDescriptorPool new_pool;
	
	if (m_ready_pools.size() != 0)
	{
		new_pool = m_ready_pools.back();
		m_ready_pools.pop_back();
	}
	else
	{
		//need to create a new pool
		new_pool = create_pool(device, m_total_descriptors_count_per_pool, m_ratios);

		m_total_descriptors_count_per_pool = static_cast<uint32_t>(m_total_descriptors_count_per_pool * 1.5f);
		if (m_total_descriptors_count_per_pool > 4092)
		{
			m_total_descriptors_count_per_pool = 4092;
		}
	}

	return new_pool;
}

VkDescriptorPool DescriptorAllocator::create_pool(VkDevice device, uint32_t total_descriptors_count, std::span<PoolSizeRatio> pool_ratios)
{	
	float ratios_sum = 0.0f;
	for (PoolSizeRatio ratio : pool_ratios)
	{
		ratios_sum += ratio.ratio;
	}

	std::vector<VkDescriptorPoolSize> pool_sizes;

	for (PoolSizeRatio ratio : pool_ratios)
	{
		pool_sizes.push_back(VkDescriptorPoolSize{
			.type = ratio.type,
			.descriptorCount = uint32_t( (ratio.ratio / ratios_sum) * total_descriptors_count)
			});
	}

	VkDescriptorPoolCreateInfo pool_info = {};
	pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
	pool_info.flags = 0;
	pool_info.maxSets = total_descriptors_count;
	pool_info.poolSizeCount = (uint32_t)pool_sizes.size();
	pool_info.pPoolSizes = pool_sizes.data();

	VkDescriptorPool new_pool;
	vkCreateDescriptorPool(device, &pool_info, nullptr, &new_pool);
	return new_pool;
}

void DescriptorAllocator::init(VkDevice device, uint32_t initial_total_descriptors_count, std::span<PoolSizeRatio> pool_ratios)
{
	m_ratios.clear();

	for (auto ratio : pool_ratios)
	{
		m_ratios.push_back(ratio);
	}

	VkDescriptorPool new_pool = create_pool(device, initial_total_descriptors_count, pool_ratios);

	m_total_descriptors_count_per_pool = static_cast<uint32_t>(initial_total_descriptors_count * 1.5f); //grow it next allocation

	m_ready_pools.push_back(new_pool);
}

void DescriptorAllocator::clear_pools(VkDevice device)
{
	for (auto pool : m_ready_pools)
	{
		vkResetDescriptorPool(device, pool, 0);
	}

	for (auto pool : m_full_pools)
	{
		vkResetDescriptorPool(device, pool, 0);
		m_ready_pools.push_back(pool);
	}

	m_full_pools.clear();
}

void DescriptorAllocator::destroy_pools(VkDevice device)
{
	for (auto pool : m_ready_pools)
	{
		vkDestroyDescriptorPool(device, pool, nullptr);
	}

	m_ready_pools.clear();
	
	for (auto pool : m_full_pools)
	{
		vkDestroyDescriptorPool(device, pool, nullptr);
	}
	
	m_full_pools.clear();
}

VkDescriptorSet DescriptorAllocator::allocate(VkDevice device, VkDescriptorSetLayout layout, void* pNext)
{
	//get or create a pool to allocate from
	VkDescriptorPool pool_to_use = get_pool(device);

	VkDescriptorSetAllocateInfo alloc_info = {};
	alloc_info.pNext = pNext;
	alloc_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
	alloc_info.descriptorPool = pool_to_use;
	alloc_info.descriptorSetCount = 1;
	alloc_info.pSetLayouts = &layout;

	VkDescriptorSet descriptor_set;
	VkResult result = vkAllocateDescriptorSets(device, &alloc_info, &descriptor_set);

	//allocation failed. Try again
	if (result == VK_ERROR_OUT_OF_POOL_MEMORY || result == VK_ERROR_FRAGMENTED_POOL)
	{
		m_full_pools.push_back(pool_to_use);

		pool_to_use = get_pool(device);
		alloc_info.descriptorPool = pool_to_use;

		VK_CHECK(vkAllocateDescriptorSets(device, &alloc_info, &descriptor_set));
	}

	m_ready_pools.push_back(pool_to_use);
	
	return descriptor_set;
}

void DescriptorSetWriter::add_buffer_write(int binding, VkBuffer buffer, size_t size, size_t offset, VkDescriptorType type)
{
	VkDescriptorBufferInfo& info = m_buffer_infos.emplace_back(VkDescriptorBufferInfo{
		.buffer = buffer,
		.offset = offset,
		.range = size
		});

	VkWriteDescriptorSet write = { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };

	write.dstBinding = binding;
	write.dstSet = VK_NULL_HANDLE; //left empty for now until we need to write it
	write.descriptorCount = 1;
	write.descriptorType = type;
	write.pBufferInfo = &info;

	m_writes.push_back(write);
}

void DescriptorSetWriter::add_image_write(int binding, VkImageView image, VkSampler sampler, VkImageLayout layout, VkDescriptorType type)
{
	VkDescriptorImageInfo& info = m_image_infos.emplace_back(VkDescriptorImageInfo{
		.sampler = sampler,
		.imageView = image,
		.imageLayout = layout
		});

	VkWriteDescriptorSet write = { .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };

	write.dstBinding = binding;
	write.dstSet = VK_NULL_HANDLE; //left empty for now until we need to write it
	write.descriptorCount = 1;
	write.descriptorType = type;
	write.pImageInfo = &info;

	m_writes.push_back(write);
}

void DescriptorSetWriter::clear()
{
	m_writes.clear();
	m_image_infos.clear();
	m_buffer_infos.clear();
}

void DescriptorSetWriter::write_descriptor_set(VkDevice device, VkDescriptorSet descriptor_set)
{
	for (VkWriteDescriptorSet& write : m_writes)
	{
		write.dstSet = descriptor_set;
	}

	vkUpdateDescriptorSets(device, (uint32_t)m_writes.size(), m_writes.data(), 0, nullptr);
}