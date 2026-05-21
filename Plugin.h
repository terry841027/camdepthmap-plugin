#pragma once
#include <FFGLSDK.h>

enum ParamIndex {
    PARAM_INVERT = 0,   // 0 = bright is near, 1 = dark is near
    PARAM_CONTRAST,     // gamma curve: 0.5 = linear, <0.5 = stretch darks, >0.5 = stretch lights
    PARAM_SMOOTH,       // box blur radius (reduce camera noise)
    PARAM_COLOR,        // 0 = grayscale, 1 = false colour (red=near, blue=far)
    PARAM_COUNT
};

class CamDepthMap : public CFFGLPlugin {
public:
    CamDepthMap();
    FFResult InitGL(const FFGLViewportStruct* vp) override;
    FFResult ProcessOpenGL(ProcessOpenGLStruct* pGL) override;
    FFResult DeInitGL() override;
    FFResult SetFloatParameter(unsigned int index, float value) override;
    float    GetFloatParameter(unsigned int index) override;
private:
    ffglex::FFGLShader     m_shader;
    ffglex::FFGLScreenQuad m_quad;
    int   m_invert;
    float m_contrast;   // 0-1 slider value (stored as-is)
    float m_smooth;     // 0-1 slider value
    float m_color;      // 0-1 slider value (>0.5 = false colour)
    float m_aspect;
};
