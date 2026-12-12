#version 430 core

#define N 128u
#define HALF_N 64u
#define LOG2_N 7u

layout(local_size_x = HALF_N, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 1) buffer values { uint[] value_buffer; };
layout(std430, binding = 2) buffer block_offsets {
  uint[] block_offset_buffer;
};

shared uint block_values[N];

void main() {
  const uint id = gl_LocalInvocationID.x;
  const uint block = gl_WorkGroupID.x;
  const uint row = gl_WorkGroupID.y;
  const uint num_blocks = gl_NumWorkGroups.x;
  const uint block_offset = block * N;
  const uint row_offset = row * N * num_blocks;

  const uvec2 local_ids = uvec2(id * 2u, id * 2u + 1u);
  const uvec2 global_ids =
      local_ids + uvec2(block_offset + row_offset, block_offset + row_offset);

  block_values[local_ids.x] = value_buffer[global_ids.x];
  if (local_ids.y == N - 1u) {
    block_values[local_ids.y] = 0u;
    const uint block_total = value_buffer[global_ids.y];
    for (int i = block; i < num_blocks; i++)
      atomicAdd(block_offset_buffer[row * num_blocks + i], block_total);
  } else {
    block_values[local_ids.y] = value_buffer[global_ids.y];
  }

  for (int i = int(LOG2_N) - 1; i >= 0; i--) {
    memoryBarrierShared();
    barrier();

    if ((local_ids.x + 1u) % (1u << (i + 1u)) == 0) {
      const uint k = block_values[local_ids.x];
      block_values[local_ids.x] += block_values[local_ids.x - (1u << i)];
      block_values[local_ids.x - (1u << i)] = k;
    } else if ((local_ids.y + 1u) % (1u << (i + 1u)) == 0) {
      const uint k = block_values[local_ids.y];
      block_values[local_ids.y] += block_values[local_ids.y - (1u << i)];
      block_values[local_ids.y - (1u << i)] = k;
    }
  }

  memoryBarrierShared();
  barrier();

  value_buffer[global_ids.x] = block_values[local_ids.x];
  value_buffer[global_ids.y] = block_values[local_ids.y];
}
