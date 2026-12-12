#pragma once

#include <ResourceManagerClass.hpp>

namespace TextureRadixSort {
	using CountBuffer = TAGResourceManager::UnmappedBuffer<GLuint>;
	using PixelKeyBuffer = TAGResourceManager::UnmappedBuffer<glm::uvec2>;

	constexpr glm::uvec2 DIMENSIONS{ 435u, 256u };
	constexpr GLuint PIXEL_STRIDE = 4u;
	constexpr GLuint WORK_GROUP_SIZE = 64u;
	constexpr GLuint TEX_NUM_WORK_GROUPS = DIMENSIONS.x / WORK_GROUP_SIZE + glm::min(1u, DIMENSIONS.x % WORK_GROUP_SIZE);

	constexpr GLuint KEY_BITS = 24u;
	constexpr GLuint KEY_BITS_PER_PASS = 8u;
	constexpr GLuint NUM_PASSES = KEY_BITS / KEY_BITS_PER_PASS;
	constexpr GLuint NUM_BUCKETS = 1u << KEY_BITS_PER_PASS;
	constexpr GLuint BUCKETS_NUM_WORK_GROUPS = (TEX_NUM_WORK_GROUPS * NUM_BUCKETS) / WORK_GROUP_SIZE + glm::min(1u, (TEX_NUM_WORK_GROUPS * NUM_BUCKETS) % WORK_GROUP_SIZE);
};
