#pragma once

// okn-render 2D sprite path (engine-facing, backend-agnostic). The pipeline is
// math -> Camera2D -> SpriteBatch (grouped quads) -> a backend. The software
// renderer here is the reference/headless backend; the GPU backend is sokol_gfx
// (see docs/DECISIONS.md ADR-0003). All of this depends only on okn-math.

#include <okn/render/sprite2d/image.hpp>
#include <okn/render/sprite2d/camera2d.hpp>
#include <okn/render/sprite2d/sprite.hpp>
#include <okn/render/sprite2d/sprite_batch.hpp>
#include <okn/render/sprite2d/atlas.hpp>
#include <okn/render/sprite2d/texture_atlas.hpp>
#include <okn/render/sprite2d/software_renderer.hpp>
