#include "Plugin.h"

static CFFGLPluginInfo PluginInfo(
    PluginFactory< CamDepthMap >,
    "TRDM",
    "Cam Depth Map",
    2, 1,
    1, 0,
    FF_EFFECT,
    "Live depth map from camera — estimates depth using luminance",
    "FleetView"
);

static const char* kVert = R"glsl(
#version 410 core
uniform vec2 MaxUV;
layout(location = 0) in vec4 vPosition;
layout(location = 1) in vec2 vUV0;
out vec2 vUV;
void main() {
    gl_Position = vPosition;
    vUV = vUV0 * MaxUV;
}
)glsl";

static const char* kFrag = R"glsl(
#version 410 core

uniform sampler2D InputTexture;
uniform vec2  MaxUV;
uniform int   Invert;       // 0 = bright near, 1 = dark near
uniform float Contrast;     // slider 0-1 → gamma pow(depth, gamma)
uniform float Smooth;       // slider 0-1 → box blur radius
uniform float FalseColor;   // >0.5 = false colour, else grayscale

in  vec2 vUV;
out vec4 fragColor;

// Luminance (ITU-R BT.709)
float luma(vec3 rgb) {
    return dot(rgb, vec3(0.2126, 0.7152, 0.0722));
}

void main() {
    // Optional smooth pass (5-tap cross) — reduces camera noise
    vec3 col;
    if (Smooth > 0.005) {
        float r = Smooth * 0.025;
        vec2 uMax = MaxUV;
        col  = texture(InputTexture, vUV).rgb;
        col += texture(InputTexture, clamp(vUV + vec2( r,  0.0), vec2(0.0), uMax)).rgb;
        col += texture(InputTexture, clamp(vUV + vec2(-r,  0.0), vec2(0.0), uMax)).rgb;
        col += texture(InputTexture, clamp(vUV + vec2( 0.0,  r), vec2(0.0), uMax)).rgb;
        col += texture(InputTexture, clamp(vUV + vec2( 0.0, -r), vec2(0.0), uMax)).rgb;
        col /= 5.0;
    } else {
        col = texture(InputTexture, vUV).rgb;
    }

    // Depth from luminance: bright = near (depth 0) by default
    float depth = luma(col);
    if (Invert == 1) depth = 1.0 - depth;

    // Contrast — gamma curve:
    //   Contrast=0.0 → gamma=0.1 (very bright, stretches darks)
    //   Contrast=0.5 → gamma=1.0 (linear)
    //   Contrast=1.0 → gamma=3.0 (dark, stretches lights)
    float gamma = Contrast * 2.9 + 0.1;
    depth = pow(clamp(depth, 0.0, 1.0), gamma);

    // Output
    vec3 outCol;
    if (FalseColor > 0.5) {
        // False colour: near = red, mid = green, far = blue
        vec3 nearC = vec3(1.0, 0.08, 0.08);
        vec3 midC  = vec3(0.08, 1.0, 0.08);
        vec3 farC  = vec3(0.08, 0.08, 1.0);
        outCol = (depth < 0.5)
            ? mix(nearC, midC, depth * 2.0)
            : mix(midC,  farC, (depth - 0.5) * 2.0);
    } else {
        outCol = vec3(depth);
    }

    fragColor = vec4(outCol, 1.0);
}
)glsl";

CamDepthMap::CamDepthMap()
    : m_invert(0), m_contrast(0.5f), m_smooth(0.0f), m_color(0.0f), m_aspect(1.f)
{
    SetMinInputs(1);
    SetMaxInputs(1);
    SetParamInfo(PARAM_INVERT,   "Invert",       FF_TYPE_STANDARD, 0.0f);
    SetParamInfo(PARAM_CONTRAST, "Contrast",     FF_TYPE_STANDARD, 0.5f);
    SetParamInfo(PARAM_SMOOTH,   "Smooth",       FF_TYPE_STANDARD, 0.0f);
    SetParamInfo(PARAM_COLOR,    "False Color",  FF_TYPE_STANDARD, 0.0f);
}

FFResult CamDepthMap::InitGL(const FFGLViewportStruct* vp) {
    m_aspect = (vp->height > 0) ? (float)vp->width / vp->height : 1.f;
    if (!m_shader.Compile(kVert, kFrag)) return FF_FAIL;
    if (!m_quad.Initialise()) return FF_FAIL;
    return CFFGLPlugin::InitGL(vp);
}

FFResult CamDepthMap::DeInitGL() {
    m_shader.FreeGLResources();
    m_quad.Release();
    return FF_SUCCESS;
}

FFResult CamDepthMap::ProcessOpenGL(ProcessOpenGLStruct* pGL) {
    if (!pGL->numInputTextures || !pGL->inputTextures[0]) return FF_FAIL;
    FFGLTextureStruct& tex = *(pGL->inputTextures[0]);
    if (!tex.Handle) return FF_FAIL;

    float maxU = tex.HardwareWidth  ? (float)tex.Width  / tex.HardwareWidth  : 1.f;
    float maxV = tex.HardwareHeight ? (float)tex.Height / tex.HardwareHeight : 1.f;

    ffglex::ScopedShaderBinding     shaderBinding(m_shader.GetGLID());
    ffglex::ScopedSamplerActivation samplerActivation(0);
    ffglex::Scoped2DTextureBinding  textureBinding(tex.Handle);

    m_shader.Set("InputTexture", 0);
    m_shader.Set("MaxUV",        maxU, maxV);
    m_shader.Set("Invert",       m_invert);
    m_shader.Set("Contrast",     m_contrast);
    m_shader.Set("Smooth",       m_smooth);
    m_shader.Set("FalseColor",   m_color);
    m_quad.Draw();

    return FF_SUCCESS;
}

FFResult CamDepthMap::SetFloatParameter(unsigned int idx, float val) {
    switch (idx) {
        case PARAM_INVERT:   m_invert   = (val > 0.5f) ? 1 : 0; break;
        case PARAM_CONTRAST: m_contrast = val;                   break;
        case PARAM_SMOOTH:   m_smooth   = val;                   break;
        case PARAM_COLOR:    m_color    = val;                   break;
        default: return FF_FAIL;
    }
    return FF_SUCCESS;
}

float CamDepthMap::GetFloatParameter(unsigned int idx) {
    switch (idx) {
        case PARAM_INVERT:   return (float)m_invert;
        case PARAM_CONTRAST: return m_contrast;
        case PARAM_SMOOTH:   return m_smooth;
        case PARAM_COLOR:    return m_color;
        default: return 0.f;
    }
}
