---
name: write-nap-shaders
description: |
  Write or edit GLSL vertex (.vert) and fragment (.frag) shaders for the NAP engine, following the conventions distilled from nap/demos: the auto-bound `nap` matrix UBO, the material `UBO` struct, standard vertex inputs, samplers, specialization constants, includes and the JSON/C++ wiring. Triggers on "write a shader", "create a .vert/.frag", "nap shader", "GLSL shader for nap".
---

# Writing NAP GLSL shaders

NAP renders through Vulkan (shaders are cross-compiled from GLSL to SPIR-V at load time via glslang). All shaders studied in `nap/demos` follow the conventions below. When writing a new shader, model it closely on the closest demo shader (`demos/helloworld/data/shaders/helloworld/world.vert|frag` is the canonical minimal pair; `demos/audiovisualfft/data/shaders/phongvec4.*` for a lit one).

## File basics

- One `.vert` and one `.frag` per shader program, stored in the app's or module's `data/shaders/<name>/` folder.
- First line of code: `#version 450 core`. GLSL 450 syntax throughout (`in`/`out`, `texture()`, no `varying`/`attribute`/`texture2D`).
- Demo files carry the MPL 2.0 header comment; match the surrounding files.
- Style: tabs for indent; document UBO members with trailing `//< Description` comments — the NAP editor GUI shows these.

## The `nap` UBO (engine-provided matrices)

The engine fills a UBO *named `nap`* automatically every draw for `RenderableMeshComponentInstance`. Declare it identically in every stage that needs it (shared UBOs must match exactly between stages, or shader loading fails with a "size mismatch between shader stages" error):

```glsl
uniform nap
{
	mat4 projectionMatrix;
	mat4 viewMatrix;
	mat4 modelMatrix;
	mat4 normalMatrix;
	vec3 cameraPosition;
} mvp;
```

- Member names and order are fixed by the engine (`renderglobals.h`: `mvpStruct = "nap"`, plus `modelMatrix`, `viewMatrix`, `projectionMatrix`, `normalMatrix`, `cameraPosition`). The instance name (`mvp`) is a convention; use it.
- A stage may declare a leading subset (post-process vertex shaders often stop after `modelMatrix`), but never reorder or rename members, and keep subsets consistent with what other stages of the same program declare.
- Standard transform:

```glsl
vec4 world_position = mvp.modelMatrix * vec4(in_Position, 1.0);
gl_Position = mvp.projectionMatrix * mvp.viewMatrix * world_position;
```

- Normals: `normalize((mvp.normalMatrix * vec4(in_Normal, 0.0)).xyz)` (the engine supplies the normal matrix; do not derive it).
- There is **no automatic time/uniform for delta time or FPS**. Animation values must be written every frame from app code into the material UBO (see Wiring) or driven through `nap::Parameter` mappings.

## The material `UBO` (your uniforms)

Shader-specific uniforms go in a single UBO named exactly `UBO` — this is the struct the material system binds by name:

```glsl
uniform UBO
{
	vec3	colorOne;						//< Mix Color One
	vec3	colorTwo;						//< Mix Color Two
	float	alpha;							//< Alpha
} ubo;
```

- Declaration order matters: values are packed by the engine in declaration order (std140), and the material's uniform list must match names and types.
- Types usable with the resource/instance system: `float`, `vec2`, `vec3`, `vec4`, `int`, `uint`, `bool`, `mat4`, arrays of these, and nested structs (nested structs become child `UniformStruct`s in JSON, e.g. `struct { vec3 mPosition; float mIntensity; } light;` mirrors a `nap::UniformStruct` named `light`).
- Declare `UBO` identically in both stages when both use it.

## Vertex inputs and fragment outputs

Default shader input names the engine auto-binds to standard mesh attributes (from `renderglobals.h`); prefer them so no explicit binding is needed:

| Shader input | Mesh attribute |
|---|---|
| `in_Position` | Position |
| `in_Normals` | Normal (note: `in_Normal` also appears in demos, but the engine default is `in_Normals`) |
| `in_UV0` (`in_UV1`, …) | UV0 (UV1, …) |
| `in_Color0` | Color0 |
| `in_Tangent` / `in_Bitangent` | Tangent / Bitangent |

Any input not matching a default must be bound explicitly via the material's `VertexAttributeBindings`. Fragment output is conventionally `out vec4 out_Color;`. Interpolants passed vertex→frag are named `pass<Something>` (e.g. `passUV0`, `passNormal`, `passPosition` — world-space position and world-space normal are the usual set).

## Samplers

Declare plain samplers (`uniform sampler2D inWorldTexture;`, `samplerCube`, `sampler2DArray`, `samplerCubeShadow`, …). They are bound by *name* from the material's `Samplers` list (`nap::Sampler2D` / `SamplerCube` / `Sampler2DArray` / `SamplerCubeArray` resources referencing a texture resource). Shadow samplers (`sampler2DShadow`/`samplerCubeShadow`) need `EnableCompare` on the sampler resource.

## Specialization constants

For per-material compile-time constants use GLSL specialization constants:

```glsl
layout (constant_id = 0) const uint QUAD_SAMPLE_COUNT = 8;
```

Values are overridden per material through `nap::ShaderConstant` entries (`Name`/`Value`) in the material's `Constants` list.

## Includes

Shared chunks live in module `data/shaders` folders as `.glslinc` files. At the top of a shader that needs them:

```glsl
#extension GL_GOOGLE_include_directive : enable
#include "maxlights.glslinc"
#include "light.glslinc"
#include "utils.glslinc"
#include "shadow.glslinc"
```

Include search paths are: `shaders` (app data), the shader file's own folder, and every module's `data/shaders` folder (unless the `ShaderFromFile` resource sets `RestrictModuleIncludes`). Useful chunks (in `naprenderadvanced/data/shaders`): `maxlights.glslinc` (defines `MAX_LIGHTS`), `light.glslinc` (`Light` struct + helpers), `shadow.glslinc`, `blinnphongutils.glslinc`/`blinnphongmaterial.glslinc`, `utils.glslinc` (`EPSILON`, misc), `noise.glslinc`, `poissondisk.glslinc`, `cubemap.glslinc`.

## Vulkan/GLSL gotchas

- NAP is Vulkan-backed: when sampling shadow maps, world→light coordinates must have Y flipped (`coord.y = -coord.y;` after transforming by the light view-projection, then NDC `[-1,1]` remapped to `[0,1]` — see `phongvec4.vert/frag`).
- Depth in the shadow path uses `nonLinearDepth(frag_depth, near, far)` from `shadow.glslinc`.
- Keep `gl_Position` computation as `proj * view * world_pos` (world position computed once if also needed for lighting).

## Wiring in the app JSON

A shader pair becomes usable through three resources (in the app's `.json` resource file):

1. `nap::ShaderFromFile` — `mID`, plus `VertShader`/`FragShader` paths relative to `data/` (e.g. `"shaders/helloworld/world.vert"`), and `RestrictModuleIncludes` (bool, usually false).
2. `nap::Material` — `Shader` referencing the shader resource; `Uniforms` may pre-seed values as a `nap::UniformStruct` named `"UBO"` containing typed children (`nap::UniformFloat`, `UniformVec2/3/4`, `UniformInt`, `UniformUInt`, `UniformBool`, `UniformMat4`, arrays, and nested `UniformStruct`s), each with `Name` matching a UBO member and `Value`/`Values`; `Samplers` as above; `VertexAttributeBindings` (`MeshAttributeID`→`ShaderAttributeID`) when not using defaults; `Constants` for specialization constants; `BlendMode`, `DepthMode`.
3. `nap::MaterialInstance` on the renderable component referencing the material (per-instance `Uniforms`/`Samplers`/`Constants` override the material).

## Wiring from C++

UBO members are created/updated on the material instance (they do not need to exist in JSON first):

```cpp
auto ubo = material_instance.getOrCreateUniform("UBO");
ubo->getOrCreateUniform<nap::UniformVec3Instance>("colorOne")->setValue(glm::vec3(1, 0, 0));
ubo->getOrCreateUniform<nap::UniformFloatInstance>("alpha")->setValue(0.5f);
```

Custom components commonly map UBO member names to `nap::Parameter` resource IDs as component properties (e.g. `"Ambient": "AmbientParameter"`), then copy parameter values into the UBO each frame — the pattern used by the audiovisual demos to drive shaders from audio.

## Checklist before finishing a shader

- `#version 450 core` present; GLSL 450 only.
- `uniform nap { ... } mvp;` declared with engine-exact member names/order in every stage that uses it, identical across stages.
- Shader parameters inside `uniform UBO { ... } ubo;` with `//<` docs; order = material uniform order.
- Vertex inputs use `in_Position` / `in_Normals` / `in_UV0` / `in_Color0` defaults (or explicit `VertexAttributeBindings` are added).
- Fragment writes `out vec4 out_Color;`.
- Any new shader files are referenced from a `nap::ShaderFromFile` + `nap::Material` in the app's data JSON (see the add-nap-resource skill for editing those files).
