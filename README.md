# New Engine Tools

These are some tools for my new 3d engine.

The first tool is `objtomdl` that converts a .obj file to a .mdl file (a custom file format of new engine).


Here are the specifications:

# File formats

## Model format

Model format:
- magic:          `char[4]` (`neng` in ascii)
- num_vertices:   `uint32_t`
- num_frames:     `uint32_t`
- texture_size:   `uint32_t`
- vertices:       `vertex[num_vertices * num_animations]`
- texture:        `byte[texture_size]` (embedded PNG).

Vertex format:
- position: `vec3`
- normal:   `vec3`
- uv:       `vec2`
