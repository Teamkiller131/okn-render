#include <okn/render/mesh3d/mesh_renderer.hpp>

#include <cstdint>
#include <vector>

#if defined(_MSC_VER)
#pragma warning(push, 0)
#endif
#include <sokol_gfx.h>
#if defined(_MSC_VER)
#pragma warning(pop)
#endif

#include <okn/math/algebra/mat4.hpp>

namespace okn::render::mesh3d {
namespace {

struct V3 { float px, py, pz, nx, ny, nz; };

// HLSL (D3D11). MVP uploaded column-major; HLSL packs cbuffer matrices column-major,
// so mul(mvp, v) is correct with okn::math::Mat4 storage (same as the 2D path).
const char* kVs =
    "cbuffer vs_params : register(b0) { float4x4 mvp; float4x4 model; };\n"
    "struct vs_in { float3 pos: POSITION; float3 nrm: NORMAL; };\n"
    "struct vs_out { float4 pos: SV_Position; float3 nrm: NORMAL; };\n"
    "vs_out main(vs_in inp) {\n"
    "  vs_out o; o.pos = mul(mvp, float4(inp.pos, 1.0));\n"
    "  o.nrm = normalize(mul((float3x3)model, inp.nrm));\n"   // world-space normal (handles yaw)
    "  return o;\n"
    "}\n";

const char* kFs =
    "cbuffer fs_params : register(b0) { float4 color; float4 light; };\n"
    "float4 main(float4 pos: SV_Position, float3 nrm: NORMAL): SV_Target {\n"
    "  float3 N = normalize(nrm);\n"
    "  float diff = max(dot(N, -normalize(light.xyz)), 0.0);\n"
    "  float lit = 0.35 + 0.65 * diff;\n"            // ambient + lambert
    "  return float4(color.rgb * lit, color.a);\n"
    "}\n";

} // namespace

struct MeshRenderer::Impl {
    sg_pipeline pip{};
    sg_shader shader{};
    sg_buffer vbuf{};
    sg_buffer ibuf{};
    Mat4 viewproj{};
    float light[3] = {-0.4f, -1.0f, -0.5f};
    bool ready = false;
};

MeshRenderer::MeshRenderer() : impl_(std::make_unique<Impl>()) {}
MeshRenderer::~MeshRenderer() { shutdown(); }

void MeshRenderer::init() {
    Impl& d = *impl_;
    if (d.ready) { return; }

    // Unit cube centered at origin, half-extent 0.5, per-face normals (24 verts).
    const float n[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    const float t[6][3] = {{0, 1, 0}, {0, 1, 0}, {1, 0, 0}, {1, 0, 0}, {1, 0, 0}, {1, 0, 0}};
    const float b[6][3] = {{0, 0, 1}, {0, 0, 1}, {0, 0, 1}, {0, 0, 1}, {0, 1, 0}, {0, 1, 0}};
    const float s1[4] = {-1, 1, 1, -1};
    const float s2[4] = {-1, -1, 1, 1};
    std::vector<V3> verts;
    std::vector<std::uint16_t> idx;
    for (int f = 0; f < 6; ++f) {
        const auto base = static_cast<std::uint16_t>(verts.size());
        for (int c = 0; c < 4; ++c) {
            V3 v;
            v.px = 0.5f * n[f][0] + s1[c] * 0.5f * t[f][0] + s2[c] * 0.5f * b[f][0];
            v.py = 0.5f * n[f][1] + s1[c] * 0.5f * t[f][1] + s2[c] * 0.5f * b[f][1];
            v.pz = 0.5f * n[f][2] + s1[c] * 0.5f * t[f][2] + s2[c] * 0.5f * b[f][2];
            v.nx = n[f][0]; v.ny = n[f][1]; v.nz = n[f][2];
            verts.push_back(v);
        }
        idx.insert(idx.end(), {base, static_cast<std::uint16_t>(base + 1), static_cast<std::uint16_t>(base + 2),
                               base, static_cast<std::uint16_t>(base + 2), static_cast<std::uint16_t>(base + 3)});
    }

    sg_buffer_desc vbd{};
    vbd.type = SG_BUFFERTYPE_VERTEXBUFFER;
    vbd.data = sg_range{verts.data(), verts.size() * sizeof(V3)};
    d.vbuf = sg_make_buffer(&vbd);

    sg_buffer_desc ibd{};
    ibd.type = SG_BUFFERTYPE_INDEXBUFFER;
    ibd.data = sg_range{idx.data(), idx.size() * sizeof(std::uint16_t)};
    d.ibuf = sg_make_buffer(&ibd);

    sg_shader_desc sd{};
    sd.attrs[0].sem_name = "POSITION"; sd.attrs[0].sem_index = 0;
    sd.attrs[1].sem_name = "NORMAL";   sd.attrs[1].sem_index = 0;
    sd.vs.source = kVs; sd.vs.entry = "main"; sd.vs.d3d11_target = "vs_4_0";
    sd.vs.uniform_blocks[0].size = sizeof(float) * 32;
    sd.vs.uniform_blocks[0].uniforms[0].name = "mvp";   sd.vs.uniform_blocks[0].uniforms[0].type = SG_UNIFORMTYPE_MAT4;
    sd.vs.uniform_blocks[0].uniforms[1].name = "model"; sd.vs.uniform_blocks[0].uniforms[1].type = SG_UNIFORMTYPE_MAT4;
    sd.fs.source = kFs; sd.fs.entry = "main"; sd.fs.d3d11_target = "ps_4_0";
    sd.fs.uniform_blocks[0].size = sizeof(float) * 8;
    sd.fs.uniform_blocks[0].uniforms[0].name = "color"; sd.fs.uniform_blocks[0].uniforms[0].type = SG_UNIFORMTYPE_FLOAT4;
    sd.fs.uniform_blocks[0].uniforms[1].name = "light"; sd.fs.uniform_blocks[0].uniforms[1].type = SG_UNIFORMTYPE_FLOAT4;
    d.shader = sg_make_shader(&sd);

    sg_pipeline_desc pd{};
    pd.shader = d.shader;
    pd.layout.attrs[0].format = SG_VERTEXFORMAT_FLOAT3;   // pos
    pd.layout.attrs[1].format = SG_VERTEXFORMAT_FLOAT3;   // normal
    pd.index_type = SG_INDEXTYPE_UINT16;
    pd.primitive_type = SG_PRIMITIVETYPE_TRIANGLES;
    pd.cull_mode = SG_CULLMODE_NONE;
    pd.depth.compare = SG_COMPAREFUNC_LESS_EQUAL;
    pd.depth.write_enabled = true;
    d.pip = sg_make_pipeline(&pd);

    d.ready = true;
}

void MeshRenderer::shutdown() {
    if (!impl_) { return; }
    Impl& d = *impl_;
    if (!d.ready) { return; }
    sg_destroy_pipeline(d.pip);
    sg_destroy_shader(d.shader);
    sg_destroy_buffer(d.vbuf);
    sg_destroy_buffer(d.ibuf);
    d.ready = false;
}

auto MeshRenderer::ready() const noexcept -> bool { return impl_ && impl_->ready; }

void MeshRenderer::set_light(const Vec3& dir) {
    impl_->light[0] = dir.x; impl_->light[1] = dir.y; impl_->light[2] = dir.z;
}

void MeshRenderer::begin(const Camera3D& cam) {
    Impl& d = *impl_;
    if (!d.ready) { return; }
    d.viewproj = cam.view_proj();
    sg_apply_pipeline(d.pip);
    sg_bindings bnd{};
    bnd.vertex_buffers[0] = d.vbuf;
    bnd.index_buffer = d.ibuf;
    sg_apply_bindings(&bnd);
}

void MeshRenderer::draw_model(const Mat4& model, Rgba8 color) {
    Impl& d = *impl_;
    if (!d.ready) { return; }
    const Mat4 mvp = d.viewproj * model;
    float vsu[32];
    for (int i = 0; i < 16; ++i) { vsu[i] = mvp.data[i]; vsu[16 + i] = model.data[i]; }
    const sg_range ur{vsu, sizeof(vsu)};
    sg_apply_uniforms(SG_SHADERSTAGE_VS, 0, &ur);

    const float fs[8] = {color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, color.a / 255.0f,
                         d.light[0], d.light[1], d.light[2], 0.0f};
    const sg_range fr{fs, sizeof(fs)};
    sg_apply_uniforms(SG_SHADERSTAGE_FS, 0, &fr);

    sg_draw(0, 36, 1);
}

void MeshRenderer::draw_box(const Vec3& center, const Vec3& half_extents, Rgba8 color, float yaw) {
    // model = translate * rotateY(yaw) * scale(2*half). Axis-aligned box faces, so
    // scale preserves normal directions (the shader renormalizes).
    const float c = std::cos(yaw), s = std::sin(yaw);
    const float sx = half_extents.x * 2.0f, sy = half_extents.y * 2.0f, sz = half_extents.z * 2.0f;
    Mat4 model{};
    for (float& e : model.data) { e = 0.0f; }
    model.data[0] = c * sx;  model.data[2] = -s * sx;
    model.data[5] = sy;
    model.data[8] = s * sz;  model.data[10] = c * sz;
    model.data[12] = center.x; model.data[13] = center.y; model.data[14] = center.z; model.data[15] = 1.0f;
    draw_model(model, color);
}

void MeshRenderer::draw_box(const Vec3& center, const Vec3& half_extents, Rgba8 color, const Quat& rot) {
    // model = translate * R(quat) * scale(2*half).
    const float x = rot.x, y = rot.y, z = rot.z, w = rot.w;
    const float sx = half_extents.x * 2.0f, sy = half_extents.y * 2.0f, sz = half_extents.z * 2.0f;
    const float r00 = 1 - 2 * (y * y + z * z), r01 = 2 * (x * y - w * z), r02 = 2 * (x * z + w * y);
    const float r10 = 2 * (x * y + w * z), r11 = 1 - 2 * (x * x + z * z), r12 = 2 * (y * z - w * x);
    const float r20 = 2 * (x * z - w * y), r21 = 2 * (y * z + w * x), r22 = 1 - 2 * (x * x + y * y);
    Mat4 model{};
    for (float& e : model.data) { e = 0.0f; }
    model.data[0] = sx * r00; model.data[1] = sx * r10; model.data[2] = sx * r20;   // col0
    model.data[4] = sy * r01; model.data[5] = sy * r11; model.data[6] = sy * r21;   // col1
    model.data[8] = sz * r02; model.data[9] = sz * r12; model.data[10] = sz * r22;  // col2
    model.data[12] = center.x; model.data[13] = center.y; model.data[14] = center.z; model.data[15] = 1.0f;
    draw_model(model, color);
}

} // namespace okn::render::mesh3d
