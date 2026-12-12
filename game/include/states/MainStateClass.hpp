#pragma once

#include <BaseStateClass.hpp>
#include <HUDManagerClass.hpp>
#include <radix_sort/TextureRadixSort.hpp>

class MainState : public TAGBaseState {
public:
	MainState();

	std::string mainLoop() override;
	void enter() override {};
	void exit() override {};
	void mouseCallback() override {};
	void framebufferSizeCallback() override {};
	void iconifyCallback() override {};
private:
	TextureRadixSort::PixelKeyBuffer pixel_key_buffer{
		TextureRadixSort::DIMENSIONS.x * TextureRadixSort::DIMENSIONS.y, 
		1, TAGResourceManager::BufferAccess::STATIC, false
	};
	TextureRadixSort::CountBuffer block_digit_histogram{
		TextureRadixSort::TEX_NUM_WORK_GROUPS * TextureRadixSort::NUM_BUCKETS * TextureRadixSort::DIMENSIONS.y,
		1, TAGResourceManager::BufferAccess::STATIC, false
	};
	TextureRadixSort::CountBuffer prefix_sum_block_offsets{
		TextureRadixSort::BUCKETS_NUM_WORK_GROUPS * TextureRadixSort::DIMENSIONS.y,
		1, TAGResourceManager::BufferAccess::STATIC, false
	};
	TAGHUDManager hud{ TAGResourceManager::BufferAccess::STATIC, 2u };
	TAGShaderManager shaders{};

	void computeHistogram(GLuint pass);
	void computeHistogramPrefixSum();
};
