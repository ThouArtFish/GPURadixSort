#version 430 core

#define N 128u
#define HALF_N 64u

layout(local_size_x = HALF_N, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 1) buffer values { uint[] value_buffer; };
layout(std430, binding = 2) buffer block_offsets {
  uint[] block_offset_buffer;
};

shared uint block_sum_offset;

void main() {
  const uint id = gl_LocalInvocationID.x;
  const uint block = gl_WorkGroupID.x + 1u;
  const uint row = gl_WorkGroupID.y;
  const uint num_blocks = gl_NumWorkGroups.x;
  const uint global_offset = block * N + row * N * num_blocks;

  const uvec2 global_ids =
      uvec2(id * 2u + global_offset, id * 2u + 1u + global_offset);

  if (id == 0u)
    block_sum_offset = block_offset_buffer[row * num_blocks + block - 1u];

  memoryBarrierShared();
  barrier();

  value_buffer[global_ids.x] += block_sum_offset;
  value_buffer[global_ids.y] += block_sum_offset;
}
