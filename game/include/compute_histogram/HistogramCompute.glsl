#version 430 core

#define N 128u
#define HALF_N 64u
#define BITS_PER_PASS 8u
#define MAX_DIGIT (1u << BITS_PER_PASS)

layout(local_size_x = HALF_N, local_size_y = 1, local_size_z = 1) in;

layout(rgba8ui, binding = 0) readonly uniform image2D tex;
layout(std430, binding = 1) buffer block_histograms {
  uint[] block_hist_buffer;
};

uniform uint pass;

shared uint local_hist[N];

void main() {
  const ivec2 dim = imageSize(tex);
  const uint id = gl_LocalInvocationID.x;
  const uint block = gl_WorkGroupID.x;
  const uint row = gl_WorkGroupID.y;
  const uint num_blocks = gl_NumWorkGroups.x;
  const uint block_offset = block * N;
  const uint row_offset = row * N * num_blocks;

  const uvec2 local_ids = uvec2(id * 2u, id * 2u + 1u);
  const uvec2 pixel_ids = local_ids + uvec2(block_offset, block_offset);
  const uvec2 global_ids = pixel_ids + uvec2(row_offset, row_offset);
}
