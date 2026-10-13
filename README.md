# Raytracer — G-OOP-400

A 3D raytracing engine written in C++23.  
Plugin-based architecture: shapes, materials, and shaders are compiled as dynamic libraries (`.so`) and loaded at runtime.

---

## Table of Contents

1. [Features](#features)
2. [Dependencies](#dependencies)
3. [Build](#build)
4. [Usage](#usage)
5. [Scene File Format](#scene-file-format)
   - [Camera](#camera)
   - [Primitives](#primitives)
   - [Lights](#lights)
   - [Imports](#imports)
6. [Supported Shapes](#supported-shapes)
7. [Materials](#materials)
8. [Post-Processing Shaders](#post-processing-shaders)
9. [Architecture](#architecture)
10. [Adding a Module](#adding-a-module)
11. [Example Scenes](#example-scenes)

---

## Features

- Recursive raytracing with configurable bounce depth
- **11 shapes**: sphere, plane, box, cone, cylinder, torus, triangle, OBJ mesh, Mandelbulb, Tanglecube, Möbius strip
- **5 materials**: matte (Lambertian), plastic, metal (PBR/GGX microfacet), mirror, water (dielectric)
- **3 post-processing shaders**: Gaussian blur, edge detection (Mexican hat), triangle pixelation
- BVH (Bounding Volume Hierarchy) acceleration for ray-scene intersection
- Multi-threaded rendering (row-level parallelization)
- Real-time preview via SFML
- PPM image export
- Modular scene composition via `imports`

---

## Dependencies

| Library | Role |
|---|---|
| **CMake ≥ 3.28** | Build system |
| **GCC / Clang** (C++23) | Compiler |
| **libconfig++** | Scene file parsing |
| **SFML** (Graphics, Window, System) | Real-time GUI preview |

**Install (Debian / Ubuntu):**

```bash
sudo apt install cmake g++ libconfig++-dev libsfml-dev
```

---

## Build

```bash
./make.sh
```

This script:
1. Configures the project with CMake (`cmake -B build/`)
2. Compiles the executable and all plugins (`make -C build/`)
3. Moves `raytracer` to the project root
4. Copies all `.so` files into `plugins/`

The `raytracer` binary and the `plugins/` directory must be in the same working directory.

---

## Usage

```
./raytracer [options] SCENE_FILE
```

| Option | Description |
|---|---|
| `-h` | Display help |
| `-b` | Enable the SFML window (live preview) |
| `-t N` | Render with N threads |
| `-r N` | Number of ray bounces per hit (default: 50) |
| `-o FILE` | Export the render to FILE in PPM format |
| `-s NAME INTENSITY` | Apply post-processing shader NAME with given intensity |

**Examples:**

```bash
# Basic render
./raytracer scenes/showroom.scene

# 8 threads, 100 bounces, PPM export
./raytracer -t 8 -r 100 -o result.ppm scenes/test_all_materials.scene

# Live GUI preview with Gaussian blur
./raytracer -b -s blur 5 scenes/torus_demo.scene

# Two combined shaders
./raytracer -s blur 3 -s mexican 100 -o output.ppm scenes/mandelbulb_scene.scene
```

**Available shaders:**

| Name | Intensity range | Recommended value |
|---|---|---|
| `blur` | 1 – ∞ | ~5 |
| `mexican` | 1 – 100 | 100 |
| `trianglepp` | 1 – 100 | ~25 |

---

## Scene File Format

Scene files use the **libconfig++** syntax (`.scene` extension).

```
camera: { ... };
primitives: { ... };
lights: { ... };
imports = ( "other_scene.scene" );
```

### Camera

```
camera:
{
    resolution  = { width = 1920; height = 1080; };
    position    = { x = 0;  y = 0;  z = 20; };
    rotation    = { x = 0;  y = 0;  z = 0;  };
    fieldOfView = 72.0;
};
```

| Field | Type | Description |
|---|---|---|
| `resolution` | object | Image dimensions in pixels |
| `position` | vector | Camera position in world space |
| `rotation` | vector | Orientation (angles in degrees around X, Y, Z) |
| `fieldOfView` | float | Horizontal field of view in degrees |

### Primitives

All primitives are declared inside the `primitives` block as lists.  
Each primitive accepts an optional `material` block (see [Materials](#materials)).

#### Sphere

```
spheres = (
    { x = 0; y = 0; z = 0; r = 10;
      color = { r = 200; g = 80; b = 80; };
      material = { type = "matte"; roughness = 0.9; };
    }
);
```

#### Plane

```
planes = (
    { axis = "Z"; position = -14; color = { r = 50; g = 50; b = 55; }; }
);
```

`axis`: `"X"`, `"Y"`, or `"Z"` — axis perpendicular to the plane.

#### Box

```
boxs = (
    { min = { x = -5; y = -5; z = -5; }; max = { x = 5; y = 5; z = 5; };
      color = { r = 0; g = 255; b = 0; };
    }
);
```

#### Cone

```
cones = (
    { x = 0; y = 0; z = 0; radius = 3; height = 10;
      color = { r = 0; g = 0; b = 255; };
    }
);
```

#### Cylinder

```
cylinders = (
    { x = 0; y = 0; z = 0; radius = 2; height = 10;
      color = { r = 255; g = 255; b = 0; };
    }
);
```

#### Torus

```
toruss = (
    { x = 0; y = 0; z = 0; R = 10; r = 3;
      color = { r = 255; g = 0; b = 255; };
    }
);
```

`R` = major radius, `r` = tube radius.

#### Triangle

```
triangles = (
    { a = { x = 0; y = 0; z = 0; };
      b = { x = 1; y = 0; z = 0; };
      c = { x = 0; y = 1; z = 0; };
      color = { r = 128; g = 128; b = 128; };
    }
);
```

#### OBJ Mesh

```
objects = (
    { file = "obj/dragon.obj"; x = 0; y = 0; z = 0;
      color = { r = 180; g = 180; b = 180; };
      material = { type = "mirror"; reflectivity = 0.3; };
    }
);
```

Loads a Wavefront `.obj` file and converts it to a triangle mesh with an internal BVH.  
The file path is relative to the **working directory** where `./raytracer` is launched.

**Supported OBJ tokens:**

| Token | Description |
|---|---|
| `v x y z` | Vertex position |
| `vn x y z` | Vertex normal |
| `f` | Face — supports all index formats below |

**Supported face index formats:**

| Format | Example |
|---|---|
| `v` | `f 1 2 3` |
| `v/vt` | `f 1/1 2/2 3/3` |
| `v//vn` | `f 1//1 2//2 3//3` |
| `v/vt/vn` | `f 1/1/1 2/2/2 3/3/3` |

Polygons with more than 3 vertices are automatically fan-triangulated.  
Per-face normals are computed by averaging the vertex normals of each triangle.

**Limitations:**
- `.mtl` material files are ignored — use the `material` and `color` fields in the scene instead.
- Texture coordinates (`vt`) are parsed but not used for shading.
- The model is positioned by adding `{ x, y, z }` to every vertex — no scale or rotation transform in the scene file.

#### Mandelbulb (3D fractal)

```
mandelbulbs = (
    { x = 0; y = 0; z = 0; power = 8;
      color = { r = 255; g = 100; b = 100; };
    }
);
```

#### Tanglecube (procedural fractal)

```
tanglecubes = (
    { x = 0; y = 0; z = 0; scale = 10;
      color = { r = 100; g = 255; b = 100; };
    }
);
```

#### Möbius Strip

```
mobiuss = (
    { x = 0; y = 0; z = 0; R = 10; w = 3;
      color = { r = 100; g = 100; b = 255; };
    }
);
```

`R` = radius, `w` = strip width.

### Lights

```
lights:
{
    ambient = 0.12;  // Ambient light coefficient (0.0 – 1.0)
    diffuse = 1.0;   // Diffuse light multiplier

    point = (
        { x = -20; y = -30; z = 50; brightness = 1.5;
          color = { r = 255; g = 255; b = 255; };
          source = true;  // Optional: makes the light source visible as a shape
        }
    );
    directional = ();
};
```

### Imports

Compose scenes from multiple files:

```
imports = ( "base_scene.scene", "objects.scene" );
```

Imported files are processed first. Camera settings defined last take priority.

---

## Supported Shapes

| Shape | Key Parameters | Type |
|---|---|---|
| Sphere | `x y z r` | Analytical |
| Plane | `axis position` | Analytical |
| Box | `min max` | Analytical |
| Cone | `x y z radius height` | Analytical |
| Cylinder | `x y z radius height` | Analytical |
| Torus | `x y z R r` | Analytical |
| Triangle | `a b c` | Analytical |
| OBJ Mesh | `file x y z` | Mesh + BVH |
| Mandelbulb | `x y z power` | Ray marching |
| Tanglecube | `x y z scale` | Ray marching |
| Möbius | `x y z R w` | Generated mesh |

---

## Materials

The `material` block is optional. Without it, a default matte material is used.

```
material = { type = "TYPE"; /* parameters */ };
```

### matte

Pure diffuse surface (Lambertian model). No reflections.

```
material = { type = "matte"; roughness = 0.9; };
```

| Parameter | Range | Description |
|---|---|---|
| `roughness` | 0.0 – 1.0 | Surface roughness |

### plastic

Lambertian diffuse + Blinn-Phong specular highlight.

```
material = { type = "plastic"; diffuse = 0.8; specular = 0.6; shininess = 96; };
```

| Parameter | Range | Description |
|---|---|---|
| `diffuse` | 0.0 – 1.0 | Diffuse component intensity |
| `specular` | 0.0 – 1.0 | Specular highlight intensity |
| `shininess` | 1 – 512 | Specular lobe size (higher = smaller, sharper highlight) |

### metal

PBR with GGX microfacet distribution and Fresnel reflectivity.

```
material = { type = "metal"; roughness = 0.15; metallic = 0.95; };
```

| Parameter | Range | Description |
|---|---|---|
| `roughness` | 0.0 – 1.0 | Microscopic surface roughness (0 = perfect mirror) |
| `metallic` | 0.0 – 1.0 | Metallic character of the surface |

### mirror

Pure specular reflection with recursive rays.

```
material = { type = "mirror"; reflectivity = 1.0; shininess = 512; };
```

| Parameter | Range | Description |
|---|---|---|
| `reflectivity` | 0.0 – 1.0 | Fraction of light reflected |
| `shininess` | 1 – 512 | Sharpness of reflections |

### water

Dielectric material: transparency + Fresnel + wave effect.

```
material = {
    type = "water";
    depth_color    = { r = 40; g = 130; b = 200; };
    transparency   = 0.65;
    wave_intensity = 0.25;
};
```

| Parameter | Range | Description |
|---|---|---|
| `transparency` | 0.0 – 1.0 | Transparency level |
| `wave_intensity` | 0.0 – 1.0 | Surface perturbation amplitude |
| `depth_color` | RGB | Color absorbed at depth |

---

## Post-Processing Shaders

Shaders are applied to the pixel buffer **after** the full render is complete.  
Multiple shaders can be combined using multiple `-s` flags.

| Shader | Effect | Recommended intensity |
|---|---|---|
| `blur` | Gaussian blur | 5 |
| `mexican` | Edge detection (Mexican hat wavelet) | 100 |
| `trianglepp` | Triangle pixelation | 25 |

---

## Architecture

```
src/
├── main.cpp              # Entry point, CLI parsing, scene loading
├── Scene.hpp/cpp         # Render orchestrator (BVH, threads, plugins)
├── Camera.hpp            # Perspective projection and ray generation
├── Ray.hpp               # Ray struct (origin + direction)
├── Vector.hpp            # 3D vector math
├── Color.hpp             # RGBA color type (8 bits per channel)
├── Light.hpp/cpp         # Light source (position, color, brightness)
├── BVH.hpp/cpp           # BVH tree for intersection acceleration
├── AABB.hpp/cpp          # Axis-Aligned Bounding Box
├── Commons.hpp/cpp       # Shared utilities (parsing, material factory)
├── ShapeRegistry.hpp     # Shape factory + singleton registry
├── DLLoader.hpp          # Dynamic library loader (dlopen / dlsym)
├── display/
│   └── draw.hpp/cpp      # Render buffer + SFML display
├── shapes/
│   ├── IShape.hpp        # Shape interface (hit, getColor, AABB...)
│   ├── AShape.hpp        # Base implementation (position, material, AABB)
│   ├── HitRecord.hpp     # Ray-shape intersection result
│   ├── sphere/
│   ├── plane/
│   ├── box/
│   ├── cone/
│   ├── cylinder/
│   ├── torus/
│   ├── triangle/
│   ├── object/           # OBJ mesh loader
│   ├── mandelbulb/
│   ├── tanglecube/
│   └── mobius/
├── materials/
│   ├── IMaterial.hpp     # Material interface (shade, reflectivity)
│   ├── matte/
│   ├── plastic/
│   ├── mirror/
│   ├── metal/
│   └── water/
└── shaders/
    ├── IShader.hpp       # Post-processing shader interface
    ├── AShader.hpp       # Shader base class
    ├── blur/
    ├── mexican/
    └── trianglepp/
```

### Class Hierarchies

```
IShape
└── AShape
    ├── Sphere / Plane / Box / Cone / Cylinder / Torus / Triangle
    ├── Object          (OBJ mesh with internal BVH)
    ├── Mandelbulb / Tanglecube   (ray marching)
    └── Mobius          (generated triangle mesh)

IMaterial
├── matte / Plastic / Mirror / metal / water

IShader
└── AShader
    ├── Blur / Mexican / Trianglepp
```

### Rendering Pipeline

```
1. Scene parsing (libconfig++)
2. Plugin loading (.so files via dlopen)
3. BVH construction from all primitives
4. Multi-threaded rendering (one task per row)
   └── For each pixel:
       a. Compute camera ray
       b. Traverse BVH → nearest intersection
       c. Lighting calculation (shadows, diffuse, specular)
       d. Material evaluation
       e. Recursive reflection rays (up to rebounds_ times)
5. Post-processing shaders (applied to the full pixel buffer)
6. PPM export and / or SFML display
```

---

## Adding a Module

The `new_module.sh` script automatically generates the skeleton for a new plugin.

```bash
./new_module.sh <type> <name>
# type: shape | material | shader
# Example:
./new_module.sh shape capsule
```

CMake automatically detects new subdirectories and produces `plugins/libshapes_capsule.so`.

### Minimal custom shape example

```cpp
// src/shapes/capsule/capsule.cpp
#include "AShape.hpp"

class Capsule : public raytracer::AShape {
public:
    std::optional<HitRecord> hit(raytracer::Ray &ray) override { /* ... */ }
    color_t getColor(HitRecord &rec) override { return color_; }
    void createBoundingBox() override { /* compute AABB */ }
};

extern "C" {
    void registerPlugin() {
        ShapeRegistry::instance().registerShape("capsule",
            [](const libconfig::Setting &cfg) {
                return std::make_shared<Capsule>(cfg);
            });
    }
}
```

Declare it in a scene file with:
```
capsules = ( { x = 0; y = 0; z = 0; /* ... */ } );
```

---

## Example Scenes

| File | Description |
|---|---|
| `scenes/basic_camera.scene` | Minimal test scene |
| `scenes/test_all_materials.scene` | Side-by-side comparison of all 5 materials |
| `scenes/showroom.scene` | Full engine showcase |
| `scenes/mandelbulb_scene.scene` | Mandelbulb fractal |
| `scenes/tanglecube_demo.scene` | Tanglecube fractal |
| `scenes/torus_demo.scene` | Torus with various materials |
| `scenes/mobius_demo.scene` | Möbius strip |
| `scenes/object.scene` | OBJ mesh loading |
| `scenes/lights_demo.scene` | Colored light effects |
| `scenes/test_material_mirror.scene` | Mirror reflections |
