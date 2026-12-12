#include <states/MainStateClass.hpp>

MainState::MainState() {
	// Compile shaders
	shaders.addShader<ProgramType::Default>({ "hud_draw", "", TAGShaderManager::DefaultProgramType::HUD_DRAW });
	shaders.addShader<ProgramType::Compute>(ProgramType::Compute{ "upsweep", "prefix_sum/BlellochUpSweepCompute.glsl" });
	shaders.addShader<ProgramType::Compute>(ProgramType::Compute{ "downsweep", "prefix_sum/BlellochDownSweepCompute.glsl" });
	shaders.addShader<ProgramType::Compute>(ProgramType::Compute{ "add_block_offset", "prefix_sum/AddBlockOffsetCompute.glsl" });
	shaders.addShader<ProgramType::Compute>(ProgramType::Compute{ "hist", "compute_histogram/HistogramCompute.glsl" });

	// Create input texture with random pixel colours
	const size_t tex_size = TextureRadixSort::DIMENSIONS.x * TextureRadixSort::DIMENSIONS.y;
	TAGTexLoader::Info start_tex_info{ .width = TextureRadixSort::DIMENSIONS.x, 
		.height = TextureRadixSort::DIMENSIONS.y, .nr_channels = TextureRadixSort::PIXEL_STRIDE };
	start_tex_info.data_container.data = new unsigned char[TextureRadixSort::PIXEL_STRIDE * tex_size];

	for (size_t i = 0; i < tex_size; i++) {
		unsigned char* pixel = start_tex_info.data_container.data + TextureRadixSort::PIXEL_STRIDE * i;

		for (size_t j = 0; j < TextureRadixSort::PIXEL_STRIDE; j++) {
			*(pixel + j) = (j < 3 ? (unsigned char)TAGUtil::randomRangeInt<unsigned int>(0u, 255u) : 255u);
		}
	}

	const auto in_tex = TAGTexLoader::textureFromInfo(start_tex_info, "in_tex", { .srgb = true, .mipmap = false });

	// Create empty output texture
	const auto out_tex = TAGTexLoader::emptyTexture("out_tex", TextureRadixSort::DIMENSIONS.x, TextureRadixSort::DIMENSIONS.y, 
		TextureRadixSort::PIXEL_STRIDE, { .srgb = true, .mipmap = false });

	// Bind all buffers and textures
	glBindImageTexture(0, in_tex.id, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA8UI);
	block_digit_histogram.bindToShader(1, TAGResourceManager::ShaderBufferType::SHADER_STORAGE, 0);
	prefix_sum_block_offsets.bindToShader(2, TAGResourceManager::ShaderBufferType::SHADER_STORAGE, 0);
	glBindImageTexture(3, out_tex.id, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA8UI);


	// Unbind all buffers and textures
	glBindImageTexture(0, 0, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA8UI);
	block_digit_histogram.unbindFromShader(1, TAGResourceManager::ShaderBufferType::SHADER_STORAGE);
	prefix_sum_block_offsets.unbindFromShader(2, TAGResourceManager::ShaderBufferType::SHADER_STORAGE);
	glBindImageTexture(3, 0, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA8UI);

	// Create quads to display textures
	hud.addImage(in_tex);
	hud.addQuad(
		{
			.position = { 0.005f, 0.2f },
			.dimensions = { 0.495f, 0.5f },
			.image_name = "in_tex"
		}
	);
	hud.addImage(out_tex);
	hud.addQuad(
		{
			.position = { 0.5f, 0.2f },
			.dimensions = { 0.495f, 0.5f },
			.image_name = "out_tex"
		}
	);
}

std::string MainState::mainLoop() {
	if (getKeyState(GLFW_KEY_ESCAPE)) return "END";

	hud.drawAll(shaders.useShader("hud"));

	return "CURRENT";
}

void MainState::computeHistogram(GLuint pass) {
	// Set pass value in shader
	const auto& compute_shader = shaders.useShader("hist");
	compute_shader.set<unsigned int>("pass", pass);

	// Dispatch compute shader
	glDispatchCompute(TextureRadixSort::TEX_NUM_WORK_GROUPS, TextureRadixSort::DIMENSIONS.y, 1);
	glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
}

void MainState::computeHistogramPrefixSum() {
	// Fill block sum buffer with zeroes
	std::vector<GLuint> zeroes(TextureRadixSort::BUCKETS_NUM_WORK_GROUPS * TextureRadixSort::DIMENSIONS.y);
	prefix_sum_block_offsets.updateBuffer(zeroes);
	glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);

	// Dispatch up sweep stage
	TAGShaderManager::Shader compute_shader = shaders.useShader("upsweep");
	glDispatchCompute(TextureRadixSort::BUCKETS_NUM_WORK_GROUPS, TextureRadixSort::DIMENSIONS.y, 1);
	glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);

	// Dispatch down sweep stage
	compute_shader = shaders.useShader("downsweep");
	glDispatchCompute(TextureRadixSort::BUCKETS_NUM_WORK_GROUPS, TextureRadixSort::DIMENSIONS.y, 1);
	glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);

	// Dispatch add block sum
	if constexpr (TextureRadixSort::BUCKETS_NUM_WORK_GROUPS > 1u) {
		compute_shader = shaders.useShader("add_block_offset");
		glDispatchCompute(TextureRadixSort::BUCKETS_NUM_WORK_GROUPS - 1u, TextureRadixSort::DIMENSIONS.y, 1);
		glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
	}
}
