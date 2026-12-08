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

```c
// c pseudocode

struct Vertex {
    vec3f position;
    vec3f normal;
    vec2f uv_diffuse;
    vec2f uv_lightmap;
    int32_t texture_index;
};

struct ModelData {
    uint32_t index_start;
    uint32_t num_indices;
    uint32_t brush_start;
    uint32_t num_brushes;
};

struct BrushData {
    uint32_t plane_start;
    uint32_t num_planes;

    // AABB
    vec3f pos;
    vec3f size;
};

struct Header {
    char magic[4]; // nbmf
    uint32_t num_models;
    uint32_t num_brushes;
    uint32_t num_planes;
    uint32_t num_vertices;
    uint32_t num_indices;
    uint32_t lightmap_size;
    uint32_t num_textures;
    uint32_t entity_str_len;
};

struct Data {
    ModelData model_data[num_models];
    BrushData brush_data[num_brushes];
    vec4f planes[num_planes]; // a*x + b*y + c*z = d, with (a, b, c) = the normal
    VertexData vertices[num_vertices];
    uint32_t indices[num_indices];
    uint8_t lightmap[3][lightmap_size * lightmap_size];
    // strings are not necessarily null terminated
    char textures[64][num_textures]; 
    char entity_str[entity_str_len];
};

struct File {
    Header header;
    Data data;
};
```

Map format:
Header:
- magic:          `char[4]` (`nbmf` in ascii)
- num_models:     `uint32_t`
- num_vertices:   `uint32_t`
- num_indices:    `uint32_t`
- num_brushes:    `uint32_t`
- num_planes:     `uint32_t`
- num_textures:   `uint32_t`
- lightmap_size:  `uint32_t`
- entity_str_len: `uint32_t`

Data:
- models_offset:  `uint32_t[num_models]`
- brushes_offset: `uint32_t[num_models]`
- vertices:       `vertex[num_vertices]`
- indices:        `uint32_t[num_indices]`
- planes:         `vec4[num_planes]`
- textures:       `char[64][num_textures]`
- lightmap:       `byte[lightmap_size]` (embedded PNG)
- entity_str:     `char[entity_str_len]`

ModelDef:
- brush_start:    `uint32_t`
- 

Vertex format:
- position:      `vec3`
- normal:        `vec3`
- uv_diffuse:    `vec2`
- uv_lightmap:   `vec2`
- texture_index: `int32_t`
