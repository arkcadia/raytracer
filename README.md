# Raytracer

**A modular C++23 rendering engine that turns scene descriptions into 3D images.**

Raytracer traces rays through a virtual scene to render geometry, shadows, and recursive reflections. It combines analytical primitives, imported meshes, and procedural surfaces with configurable materials, a live preview, and image effects.

The project brings together graphics mathematics, spatial acceleration, parallel rendering, and an extensible architecture. Shapes and post-processing effects are loaded from shared libraries at runtime, keeping the rendering core separate from individual modules.

## Highlights

- **11 geometry modules:** spheres, planes, boxes, cones, cylinders, tori, triangles, Wavefront OBJ meshes, Mandelbulbs, tanglecubes, and Möbius strips.
- **Five material models:** matte, plastic, metal, mirror, and water-style shading.
- **Recursive reflections:** configurable reflection depth for reflective materials.
- **BVH acceleration:** bounding volume hierarchies narrow intersection searches across the scene and within OBJ meshes.
- **Parallel rendering:** configurable worker threads distribute image rows across CPU cores.
- **Progressive preview:** an SFML window displays completed rows while rendering, then shows the processed result.
- **Configurable scenes:** libconfig files describe the camera, geometry, materials, and lights; imports allow scene composition.
- **Image output and effects:** PPM export, blur, warm color grading, triangle pixelation, and emissive glow.

## How rendering works

1. Load shape and effect libraries from `plugins/`.
2. Parse the scene and its imports, create primitives, and configure the camera and lights.
3. Build a BVH from the primitives' bounding boxes.
4. Generate a camera ray for each pixel and find its nearest intersection.
5. Evaluate material shading, cast shadow rays toward lights, and trace recursive reflections.
6. Apply emissive glow and enabled post-processing effects.
7. Export the image and, when requested, display it in the preview window.

Analytical shapes use direct intersection calculations. The Mandelbulb and tanglecube modules use ray marching; OBJ models and Möbius strips use triangle geometry. These approaches share the same shape interface, so the renderer can work with different representations through a common contract.

## Architecture

| Component | Responsibility |
| --- | --- |
| `Scene` | Scene construction, render passes, worker threads, effects, and export |
| `Camera`, `Ray`, `Vector` | Perspective projection and 3D mathematics |
| `BVH`, `AABB` | Spatial hierarchy and bounding-box intersection tests |
| `ShapeRegistry`, `DLLoader` | Shape factories and shared-library loading with `dlopen` / `dlsym` |
| `IShape`, `AShape` | Geometry interfaces and common shape state |
| `IMaterial` | Material shading and reflection behavior |
| `IShader`, `AShader` | Post-processing interfaces |
| `RenderBuffer` and SFML display | Row completion tracking and progressive image presentation |

Shape plugins expose `registerPlugin` to register their factories. Effect plugins expose `createShader` and `destroyShader`. The five material implementations are selected by a factory and linked into the executable; CMake also produces material shared libraries.

## Build

The current implementation targets **Linux** and requires:

| Dependency | Purpose |
| --- | --- |
| C++23 compiler, such as GCC or Clang | Engine and modules |
| CMake 3.28 or newer and Make | Build configuration and compilation |
| **SFML 3**: Graphics, Window, System | Preview window; required by the current build even for image-only rendering |
| libconfig++ headers and library | Scene parsing |
| Bash | Build and module scripts |

With these dependencies installed:

```bash
git clone https://github.com/arkcadia/raytracer.git
cd raytracer
bash make.sh
```

The script builds the executable and shared libraries, places `raytracer` in the repository root, and collects libraries in `plugins/`. Run the executable from that directory: plugin, import, and OBJ paths resolve from the current working directory.

For an optimized build:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
bash make.sh
```

## Quick start

Render the bundled sphere scene to a file:

```bash
./raytracer -t 4 -r 8 -o render.ppm scenes/normal_scene.txt
```

Open a progressive preview and export the same render:

```bash
./raytracer -b -t 4 -o render.ppm scenes/normal_scene.txt
```

Close the preview window or press `Esc` to exit. PPM images can be opened with an image viewer that supports the format.

### Command-line options

```text
./raytracer [options] SCENE_FILE
```

| Option | Description |
| --- | --- |
| `-h` | Print help |
| `-b` | Open the SFML preview |
| `-t N` | Worker thread count; default: 1 |
| `-r N` | Maximum recursive reflection depth; default: 50 |
| `-o FILE` | Export an ASCII PPM image |
| `-s NAME N` | Enable a post-processing effect with intensity N |

Use `-o`, `-b`, or both to see the output.

### Image effects

| Name | Effect | Example intensity |
| --- | --- | --- |
| `blur` | Box blur over neighboring pixels | 5 |
| `mexican` | Warm color grading with reduced blue and adjusted saturation | 100 |
| `trianglepp` | Triangle-based pixelation | 25 |

```bash
./raytracer -t 4 -s mexican 100 -o warm.ppm scenes/normal_scene.txt
./raytracer -t 4 -s blur 5 -o blurred.ppm scenes/normal_scene.txt
```

Multiple effects can be enabled with repeated `-s` flags. They are stored in an unordered map, so command-line order does not define their application order.

## Describe a scene

Scene files use libconfig syntax. Save this self-contained example as `demo.scene`:

```text
camera:
{
    resolution = { width = 800; height = 600; };
    position = { x = 0; y = 2; z = 12; };
    rotation = { x = 0; y = 0; z = 0; };
    fieldOfView = 60.0;
};

primitives:
{
    spheres = (
        {
            x = 0; y = 0; z = 0; r = 2;
            color = { r = 190; g = 95; b = 60; };
            material = {
                type = "plastic";
                diffuse = 0.8;
                specular = 0.5;
                shininess = 64;
            };
        }
    );
};

lights:
{
    ambient = 0.15;
    diffuse = 0.85;
    point = (
        {
            x = -5; y = 6; z = 8;
            brightness = 1.0;
            color = { r = 255; g = 240; b = 220; };
        }
    );
};
```

Render it with:

```bash
./raytracer -t 4 -o demo.ppm demo.scene
```

In the current camera implementation, `rotation` specifies the **world-space point to look at**, rather than Euler angles. `fieldOfView` sets the vertical field of view in degrees. Colors use integer RGB channels from 0 to 255.

### Geometry

Primitive section names follow the plugin name plus `s`, including the literal spellings `boxs`, `toruss`, and `mobiuss`.

| Shape | Scene section | Main fields |
| --- | --- | --- |
| Sphere | `spheres` | `x`, `y`, `z`, `r` |
| Plane | `planes` | `axis` ("X", "Y", or "Z"), `position` |
| Box | `boxs` | `min` and `max` vectors |
| Cone | `cones` | `x`, `y`, `z`, integer `r`, integer `h` or `height` |
| Cylinder | `cylinders` | `x`, `y`, `z`, integer `r`, integer `h` or `height`, `axis` |
| Torus | `toruss` | `x`, `y`, `z`, `R` (major radius), `r` (tube radius) |
| Triangle | `triangles` | `a`, `b`, and `c` vectors |
| OBJ mesh | `objects` | `file`, `x`, `y`, `z` |
| Mandelbulb | `mandelbulbs` | `x`, `y`, `z`, integer `p` (power) |
| Tanglecube | `tanglecubes` | `x`, `y`, `z`, `scale` |
| Möbius strip | `mobiuss` | `x`, `y`, `z`, `R`, `w` |

Each primitive can specify a `color` and an optional `material`. OBJ loading supports vertices, vertex normals, common face index formats, and fan triangulation of polygons. Mesh placement adds the supplied position to each vertex; texture mapping, MTL materials, and scene-level OBJ scaling or rotation are not implemented.

### Materials

| Type | Appearance | Configuration fields |
| --- | --- | --- |
| `matte` | Diffuse surface without recursive reflections | `roughness` |
| `plastic` | Diffuse shading with specular highlights | `diffuse`, `specular`, `shininess` |
| `metal` | GGX microfacet shading, Fresnel response, and reflections | `roughness`, `metallic` |
| `mirror` | Reflective surface | `reflectivity`, `shininess` |
| `water` | Water-style color and Fresnel shading with reflections | `depth_color`, `transparency`, `wave_intensity` |

For example, add `material = { type = "metal"; roughness = 0.2; metallic = 0.8; };` to a primitive. The water material's transparency parameter controls its shading blend; the renderer does not trace refracted rays through the surface.

### Lights and imports

The renderer supports colored point lights with `brightness`, global `ambient` and `diffuse` multipliers, and a `sky` RGB background. Spheres can be marked `emissive = true` to render their own color and contribute a glow effect. The current light parser does not implement the `directional` section.

Compose scenes with:

```text
imports = ( "camera.scene", "geometry.scene" );
```

Imports are processed before the containing file. Later camera settings take precedence; imported paths are relative to the working directory.

## Extend the engine

Add shape implementations under `src/shapes/<name>/` and effect implementations under `src/shaders/<name>/`. CMake discovers module directories when configured again.

- **Shape:** implement `IShape` or derive from `AShape`, supply intersections and bounding boxes, and export `registerPlugin` with a factory registered in `ShapeRegistry`.
- **Effect:** implement `IShader`, then export `createShader` and `destroyShader`.
- **Material:** implement `IMaterial` and add its selection logic to `parseMaterial` in `src/commons.cpp`.

`new_module.sh` creates a basic file skeleton, for example `bash new_module.sh shapes capsule`. Its interface placeholders need to be replaced with the relevant project interfaces before building.

## Explore the repository

```text
src/
├── Scene.cpp / SceneLighting.cpp  Rendering, lighting, reflections, and glow
├── Camera.hpp / Ray.hpp           Projection and ray representation
├── BVH.cpp / AABB.cpp             Spatial acceleration
├── DLLoader.hpp / ShapeRegistry.hpp
├── shapes/                       Geometry modules
├── materials/                    Surface shading implementations
├── shaders/                      Image effects
└── display/                      SFML preview and shared render buffer
scenes/                           Bundled libconfig scene files
generate_config.py                Random sphere and box generation
make.sh                           Build and plugin collection
new_module.sh                     Module skeleton generation
```

Start with [the sphere scene](scenes/normal_scene.txt) or [the generated geometry scene](scenes/scene.txt). The bundled `scenes/small_scene.txt` references an absent `scenes/basic_camera.scene`; supply that import before using it. `generate_config.py` produces a primitives block that can be combined with a camera and lights.
