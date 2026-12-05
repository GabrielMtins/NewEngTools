# New Engine Tools

These are some tools for my new 3d engine.

Tools:

- obj2mdl: converts a .obj file to the engine model format.
- shader2embed: converts shaders files to embed in a C header file.
- map2bmf(TODO): converts a .map valve format to a binary format of the engine.

Here are the specifications:

# File formats

## Model format (.mdl)

Model format:
- magic:          `char[4]` (`nmdl` in ascii)
- num_vertices:   `uint32_t`
- num_frames:     `uint32_t`
- texture_size:   `uint32_t`
- vertices:       `vertex[num_vertices * num_animations]`
- texture:        `byte[texture_size]` (embedded PNG).

Vertex format:
- position: `vec3f`
- normal:   `vec3f`
- uv:       `vec2f`

## Map format (.bmf)

Map format:
- magic:          `char[4]` (`nbmf` in ascii)
- num_objects:    `uint32_t`
- num_vertices:   `uint32_t`
- num_indices:    `uint32_t`
- entity_str_len: `uint32_t`
- vertices:       `vertex[num_vertices]`
- indices:        `uint32_t[num_indices]`
- entity_str:     `char[entity_str_len]`

Vertex format:
- position:      `vec3`
- normal:        `vec3`
- uv_diffuse:    `vec2`
- uv_lightmap:   `vec2`
- texture_index: `int32_t`
