#pragma once
#include <string>
#include <FFGLSDK.h>

enum HalftoneParam : FFUInt32
{
	PT_DOT_SIZE,
	PT_ANGLE,
	PT_SOFTNESS,
	PT_GAIN,
	PT_INVERT,
	PT_SOURCE_COLOR,
	PT_DOT_R,
	PT_DOT_G,
	PT_DOT_B,
	PT_BG_R,
	PT_BG_G,
	PT_BG_B,
	PT_RAMP_AMOUNT,
	PT_RAMP_ANGLE,
	PT_MIX,
	PT_COUNT
};

class Halftone : public CFFGLPlugin
{
public:
	Halftone();
	~Halftone();

	//CFFGLPlugin
	FFResult InitGL( const FFGLViewportStruct* vp ) override;
	FFResult ProcessOpenGL( ProcessOpenGLStruct* pGL ) override;
	FFResult DeInitGL() override;

	FFResult SetFloatParameter( unsigned int index, float value ) override;
	float GetFloatParameter( unsigned int index ) override;

private:
	ffglex::FFGLShader shader;   //!< Compiles and links the halftone shader program.
	ffglex::FFGLScreenQuad quad; //!< Full screen quad used to run the shader on every pixel.

	float params[ PT_COUNT ];
};
