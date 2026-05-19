#pragma once

namespace okn::render::builtin {

inline const char* kPbrVs = R"(

#pragma pack_matrix(row_major)

struct VSInput {
    float3 position : POSITION;
    float3 normal   : NORMAL;
    float2 texcoord : TEXCOORD0;
    float4 tangent  : TANGENT;
};

struct VSOutput {
    float4 position   : SV_Position;
    float3 world_pos  : TEXCOORD0;
    float3 normal     : TEXCOORD1;
    float2 texcoord   : TEXCOORD2;
    float3 tangent    : TEXCOORD3;
    float3 bitangent  : TEXCOORD4;
};

cbuffer FrameConstants : register(b0, space0) {
    float4x4 view;
    float4x4 projection;
    float4x4 view_projection;
    float4x4 inv_view;
    float4x4 inv_projection;
    float3   camera_position;
    float    time;
    float4   sun_direction;
    float4   sun_color;
    float    sun_intensity;
    float4   point_lights_pos[8];
    float4   point_lights_color[8];
    float    point_lights_radius[8];
    float    point_lights_intensity[8];
    uint     point_light_count;
};

cbuffer ObjectConstants : register(b0, space1) {
    float4x4 world;
    float4x4 world_inv_transpose;
    float4   base_color;
    float    metallic;
    float    roughness;
    float    ao;
};

VSOutput main(VSInput input) {
    VSOutput output;
    float4 wp = mul(float4(input.position, 1.0), world);
    output.position  = mul(wp, view_projection);
    output.world_pos = wp.xyz;
    output.normal    = normalize(mul(float4(input.normal, 0.0), world_inv_transpose).xyz);
    output.texcoord  = input.texcoord;
    output.tangent   = normalize(mul(float4(input.tangent.xyz, 0.0), world_inv_transpose).xyz);
    output.bitangent = cross(output.normal, output.tangent) * input.tangent.w;
    return output;
}

)";

inline const char* kPbrPs = R"(

#pragma pack_matrix(row_major)

#define PI 3.14159265359

struct PSInput {
    float4 position   : SV_Position;
    float3 world_pos  : TEXCOORD0;
    float3 normal     : TEXCOORD1;
    float2 texcoord   : TEXCOORD2;
    float3 tangent    : TEXCOORD3;
    float3 bitangent  : TEXCOORD4;
};

struct PSOutput {
    float4 color : SV_Target0;
};

cbuffer FrameConstants : register(b0, space0) {
    float4x4 view;
    float4x4 projection;
    float4x4 view_projection;
    float4x4 inv_view;
    float4x4 inv_projection;
    float3   camera_position;
    float    time;
    float4   sun_direction;
    float4   sun_color;
    float    sun_intensity;
    float4   point_lights_pos[8];
    float4   point_lights_color[8];
    float    point_lights_radius[8];
    float    point_lights_intensity[8];
    uint     point_light_count;
};

cbuffer ObjectConstants : register(b0, space1) {
    float4x4 world;
    float4x4 world_inv_transpose;
    float4   base_color;
    float    metallic;
    float    roughness;
    float    ao;
};

Texture2D<float4>    albedo_tex    : register(t0, space0);
Texture2D<float4>    normal_tex    : register(t1, space0);
Texture2D<float4>    metal_rough_tex : register(t2, space0);
Texture2D<float4>    ao_tex        : register(t3, space0);

SamplerState sampler_linear_wrap  : register(s0, space0);
SamplerState sampler_aniso_wrap   : register(s1, space0);
SamplerState sampler_point_wrap   : register(s2, space0);
SamplerState sampler_linear_clamp : register(s3, space0);

float D_GGX(float NdotH, float a) {
    float a2 = a * a;
    float denom = NdotH * NdotH * (a2 - 1.0) + 1.0;
    return a2 / (PI * denom * denom + 0.0001);
}

float G_SchlickGGX(float NdotV, float r) {
    float k = (r * r) / 8.0;
    return NdotV / (NdotV * (1.0 - k) + k + 0.0001);
}

float G_Smith(float NdotV, float NdotL, float r) {
    return G_SchlickGGX(NdotV, r) * G_SchlickGGX(NdotL, r);
}

float3 F_Schlick(float3 F0, float HdotV) {
    return F0 + (1.0 - F0) * pow(max(1.0 - HdotV, 0.0), 5.0);
}

float3 ACESFilm(float3 x) {
    float a = 2.51;
    float b = 0.03;
    float c = 2.43;
    float d = 0.59;
    float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

float3 evaluate_point_light(float3 N, float3 V, float3 world_pos, float3 F0, float r,
                            float3 light_pos, float3 light_color, float light_radius, float light_intensity) {
    float3 L = light_pos - world_pos;
    float dist = length(L);
    float attenuation = 1.0 / (1.0 + dist * dist / (light_radius * light_radius + 0.0001));
    L /= dist;
    float3 H = normalize(V + L);
    float NdotL = max(dot(N, L), 0.0);
    float NdotV = max(dot(N, V), 0.0);
    float NdotH = max(dot(N, H), 0.0);
    float HdotV = max(dot(H, V), 0.0);

    float D = D_GGX(NdotH, r);
    float G = G_Smith(NdotV, NdotL, r);
    float3 F = F_Schlick(F0, HdotV);

    float3 specular = (D * G * F) / (4.0 * NdotV * NdotL + 0.0001);
    float3 kD = (1.0 - F) * (1.0 - metallic);

    return (kD * base_color.rgb / PI + specular) * light_color * NdotL * attenuation * light_intensity;
}

float3 evaluate_directional(float3 N, float3 V, float3 F0, float r,
                            float3 light_dir, float3 light_color, float light_intensity) {
    float3 L = normalize(-light_dir);
    float3 H = normalize(V + L);
    float NdotL = max(dot(N, L), 0.0);
    float NdotV = max(dot(N, V), 0.0);
    float NdotH = max(dot(N, H), 0.0);
    float HdotV = max(dot(H, V), 0.0);

    float D = D_GGX(NdotH, r);
    float G = G_Smith(NdotV, NdotL, r);
    float3 F = F_Schlick(F0, HdotV);

    float3 specular = (D * G * F) / (4.0 * NdotV * NdotL + 0.0001);
    float3 kD = (1.0 - F) * (1.0 - metallic);

    return (kD * base_color.rgb / PI + specular) * light_color * NdotL * light_intensity;
}

PSOutput main(PSInput input) {
    float4 albedo_sample = albedo_tex.Sample(sampler_linear_wrap, input.texcoord);
    float3 albedo = albedo_sample.rgb * base_color.rgb;
    float alpha = albedo_sample.a;

    float3 sampled_normal = normal_tex.Sample(sampler_linear_wrap, input.texcoord).rgb * 2.0 - 1.0;
    float3 N = normalize(input.normal);
    float3 T = normalize(input.tangent);
    float3 B = normalize(input.bitangent);
    float3x3 TBN = float3x3(T, B, N);
    N = normalize(mul(sampled_normal, TBN));

    float3 V = normalize(camera_position - input.world_pos);

    float4 metal_rough = metal_rough_tex.Sample(sampler_linear_wrap, input.texcoord);
    float m = metallic * metal_rough.b;
    float r = clamp(roughness * metal_rough.g, 0.04, 1.0);

    float ao_val = ao * ao_tex.Sample(sampler_linear_wrap, input.texcoord).r;

    float3 F0 = lerp(float3(0.04, 0.04, 0.04), albedo, m);

    float3 Lo = float3(0.0, 0.0, 0.0);

    Lo += evaluate_directional(N, V, F0, r, sun_direction.xyz, sun_color.rgb, sun_intensity);

    uint count = min(point_light_count, 8u);
    for (uint i = 0; i < count; ++i) {
        float3 lp = point_lights_pos[i].xyz;
        float3 lc = point_lights_color[i].rgb;
        float lr = point_lights_radius[i];
        float li = point_lights_intensity[i];
        Lo += evaluate_point_light(N, V, input.world_pos, F0, r, lp, lc, lr, li);
    }

    float3 ambient = float3(0.03, 0.03, 0.03) * albedo * ao_val;
    float3 color = ambient + Lo;

    color = ACESFilm(color);

    PSOutput output;
    output.color = float4(color, alpha);
    return output;
}

)";

inline const char* kFullscreenVs = R"(

struct VSOutput {
    float4 position : SV_Position;
    float2 uv       : TEXCOORD0;
};

VSOutput main(uint vid : SV_VertexID) {
    VSOutput output;
    output.uv = float2((vid << 1) & 2, vid & 2);
    output.position = float4(output.uv * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);
    return output;
}

)";

inline const char* kBloomDownsamplePs = R"(

struct PSInput {
    float4 position : SV_Position;
    float2 uv       : TEXCOORD0;
};

struct PSOutput {
    float4 color : SV_Target0;
};

Texture2D<float4> input_tex : register(t0, space0);
SamplerState      linear_clamp : register(s0, space0);

static const float2 kOffsets[4] = {
    float2(-1.0, -1.0), float2( 1.0, -1.0),
    float2(-1.0,  1.0), float2( 1.0,  1.0)
};

float luminance(float3 c) {
    return dot(c, float3(0.2126, 0.7152, 0.0722));
}

PSOutput main(PSInput input) {
    float2 texel_size;
    input_tex.GetDimensions(texel_size.x, texel_size.y);
    texel_size = 1.0 / texel_size;

    float4 color = float4(0.0, 0.0, 0.0, 0.0);
    for (int i = 0; i < 4; ++i) {
        float2 sample_uv = input.uv + kOffsets[i] * texel_size;
        float4 s = input_tex.SampleLevel(linear_clamp, sample_uv, 0);
        color += s;
    }
    color *= 0.25;

    float bright = luminance(color.rgb);
    if (bright < 1.0) {
        color.rgb *= 0.0;
    }

    PSOutput output;
    output.color = color;
    return output;
}

)";

inline const char* kBloomUpsamplePs = R"(

struct PSInput {
    float4 position : SV_Position;
    float2 uv       : TEXCOORD0;
};

struct PSOutput {
    float4 color : SV_Target0;
};

Texture2D<float4> scene_tex  : register(t0, space0);
Texture2D<float4> bloom_tex  : register(t1, space0);
SamplerState      linear_clamp : register(s0, space0);

PSOutput main(PSInput input) {
    float3 scene = scene_tex.Sample(linear_clamp, input.uv).rgb;
    float3 bloom = bloom_tex.Sample(linear_clamp, input.uv).rgb;
    PSOutput output;
    output.color = float4(scene + bloom, 1.0);
    return output;
}

)";

inline const char* kTonemapPs = R"(

struct PSInput {
    float4 position : SV_Position;
    float2 uv       : TEXCOORD0;
};

struct PSOutput {
    float4 color : SV_Target0;
};

Texture2D<float4> hdr_tex : register(t0, space0);
SamplerState      point_clamp : register(s0, space0);

float3 ACESFilm(float3 x) {
    float a = 2.51;
    float b = 0.03;
    float c = 2.43;
    float d = 0.59;
    float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

PSOutput main(PSInput input) {
    float3 hdr = hdr_tex.Sample(point_clamp, input.uv).rgb;
    PSOutput output;
    output.color = float4(ACESFilm(hdr), 1.0);
    return output;
}

)";

} // namespace okn::render::builtin
