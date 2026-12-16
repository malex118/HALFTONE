#include "Halftone.h"
#include <cmath>
using namespace ffglex;

static CFFGLPluginInfo PluginInfo(
	PluginFactory< Halftone >,                            // Create method
	"HTDT",                                               // Plugin unique ID of maximum length 4.
	"Halftone",                                           // Plugin name
	2,                                                    // API major version number
	1,                                                    // API minor version number
	1,                                                    // Plugin major version number
	0,                                                    // Plugin minor version number
	FF_EFFECT,                                            // Plugin type
	"Halftone dots from brightness of the input / solid", // Plugin description
	"Halftone FFGL effect"                                // About
);

static const char _vertexShaderCode[] = R"(#version 410 core
uniform vec2 MaxUV;

layout( location = 0 ) in vec4 vPosition;
layout( location = 1 ) in vec2 vUV;

out vec2 uv;

void main()
{
	gl_Position = vPosition;
	uv = vUV * MaxUV;
}
)";

static const char _fragmentShaderCode[] = R"(#version 410 core
uniform sampler2D InputTexture;
uniform vec2 MaxUV;

uniform float DotSize;      // cell size in pixels
uniform float Angle;        // grid rotation in radians
uniform float Softness;     // 0..1, edge softness relative to cell size
uniform float Gain;         // brightness multiplier before dot size is computed
uniform float Invert;       // 0 or 1
uniform float SourceColor;  // 0 = use DotColor, 1 = dots take color of the input
uniform vec3  DotColor;
uniform vec3  BgColor;
uniform float RampAmount;   // 0..1, fades the input with a built-in gradient (useful for solid colors)
uniform float RampAngle;    // gradient direction in radians
uniform float MixAmount;    // 0 = original, 1 = full halftone

in vec2 uv;
out vec4 fragColor;

void main()
{
	vec2 texSize = vec2( textureSize( InputTexture, 0 ) );
	vec2 px      = uv * texSize;                 // pixel position inside the content area
	vec2 center  = 0.5 * MaxUV * texSize;

	// Rotated grid
	float c = cos( Angle );
	float s = sin( Angle );
	mat2 R  = mat2( c, s, -s, c );
	vec2 p  = R * ( px - center );

	vec2 cell  = ( floor( p / DotSize ) + 0.5 ) * DotSize;
	vec2 local = p - cell;

	// Sample the input once per cell (at the cell center), rotated back to image space.
	vec2 samplePx = center + cell * R;
	vec2 sampleUV = clamp( samplePx / texSize, vec2( 0.0 ), MaxUV - 0.5 / texSize );
	vec4 src      = texture( InputTexture, sampleUV );
	vec3 srcRgb   = src.rgb;
	if( src.a > 0.0 )
		srcRgb /= src.a; // InputTexture is premultiplied, work on straight colors

	float luma = dot( srcRgb, vec3( 0.299, 0.587, 0.114 ) );

	// Optional built-in gradient so a flat solid color still produces varying dot sizes.
	vec2 n      = sampleUV / MaxUV - 0.5;
	vec2 dir    = vec2( cos( RampAngle ), sin( RampAngle ) );
	float ramp  = clamp( dot( n, dir ) / ( abs( dir.x ) + abs( dir.y ) ) + 0.5, 0.0, 1.0 );
	float value = luma * mix( 1.0, ramp, RampAmount );

	value = clamp( value * Gain, 0.0, 1.0 );
	value = mix( value, 1.0 - value, Invert );

	// Area of the dot is proportional to value. 0.7071 * DotSize fully covers the cell.
	float radius = sqrt( value ) * DotSize * 0.7071;
	float aa     = max( 0.75, Softness * DotSize * 0.5 );
	float dist   = length( local );
	float mask   = 1.0 - smoothstep( radius - aa, radius + aa, dist );
	mask        *= smoothstep( 0.0, 0.02, value ); // no stray pixels when value is 0

	vec3 dotCol = mix( DotColor, srcRgb, SourceColor );
	vec3 ht     = mix( BgColor, dotCol, mask );

	vec4 original = texture( InputTexture, uv ); // premultiplied
	float a       = original.a;
	vec3 straightOriginal = original.rgb;
	if( a > 0.0 )
		straightOriginal /= a;

	vec3 result = mix( straightOriginal, ht, MixAmount );

	// Output premultiplied color
	fragColor = vec4( clamp( result * a, vec3( 0.0 ), vec3( a ) ), a );
}
)";

Halftone::Halftone()
{
	// Defaults. All values are normalized 0..1 in the host.
	params[ PT_DOT_SIZE ]     = 0.25f; // ~12 px
	params[ PT_ANGLE ]        = 0.25f; // 45 degrees
	params[ PT_SOFTNESS ]     = 0.10f;
	params[ PT_GAIN ]         = 0.50f; // x1.0
	params[ PT_INVERT ]       = 0.0f;
	params[ PT_SOURCE_COLOR ] = 1.0f;
	params[ PT_DOT_R ]        = 1.0f;
	params[ PT_DOT_G ]        = 1.0f;
	params[ PT_DOT_B ]        = 1.0f;
	params[ PT_BG_R ]         = 0.0f;
	params[ PT_BG_G ]         = 0.0f;
	params[ PT_BG_B ]         = 0.0f;
	params[ PT_RAMP_AMOUNT ]  = 0.0f;
	params[ PT_RAMP_ANGLE ]   = 0.25f;
	params[ PT_MIX ]          = 1.0f;

	SetMinInputs( 1 );
	SetMaxInputs( 1 );

	SetParamInfof( PT_DOT_SIZE, "Dot Size", FF_TYPE_STANDARD );
	SetParamInfof( PT_ANGLE, "Angle", FF_TYPE_STANDARD );
	SetParamInfof( PT_SOFTNESS, "Softness", FF_TYPE_STANDARD );
	SetParamInfof( PT_GAIN, "Gain", FF_TYPE_STANDARD );
	SetParamInfof( PT_INVERT, "Invert", FF_TYPE_BOOLEAN );
	SetParamInfof( PT_SOURCE_COLOR, "Source Color", FF_TYPE_BOOLEAN );
	SetParamInfof( PT_DOT_R, "Dot Color", FF_TYPE_RED );
	SetParamInfof( PT_DOT_G, "Dot Color_Green", FF_TYPE_GREEN );
	SetParamInfof( PT_DOT_B, "Dot Color_Blue", FF_TYPE_BLUE );
	SetParamInfof( PT_BG_R, "BG Color", FF_TYPE_RED );
	SetParamInfof( PT_BG_G, "BG Color_Green", FF_TYPE_GREEN );
	SetParamInfof( PT_BG_B, "BG Color_Blue", FF_TYPE_BLUE );
	SetParamInfof( PT_RAMP_AMOUNT, "Ramp Amount", FF_TYPE_STANDARD );
	SetParamInfof( PT_RAMP_ANGLE, "Ramp Angle", FF_TYPE_STANDARD );
	SetParamInfof( PT_MIX, "Mix", FF_TYPE_STANDARD );

	FFGLLog::LogToHost( "Created Halftone effect" );
}
Halftone::~Halftone()
{
}

FFResult Halftone::InitGL( const FFGLViewportStruct* vp )
{
	if( !shader.Compile( _vertexShaderCode, _fragmentShaderCode ) )
	{
		DeInitGL();
		return FF_FAIL;
	}
	if( !quad.Initialise() )
	{
		DeInitGL();
		return FF_FAIL;
	}

	//Use base-class init as success result so that it retains the viewport.
	return CFFGLPlugin::InitGL( vp );
}

FFResult Halftone::ProcessOpenGL( ProcessOpenGLStruct* pGL )
{
	if( pGL->numInputTextures < 1 )
		return FF_FAIL;

	if( pGL->inputTextures[ 0 ] == NULL )
		return FF_FAIL;

	//FFGL requires us to leave the context in a default state on return, so use scoped bindings.
	ScopedShaderBinding shaderBinding( shader.GetGLID() );
	ScopedSamplerActivation activateSampler( 0 );
	Scoped2DTextureBinding textureBinding( pGL->inputTextures[ 0 ]->Handle );

	shader.Set( "InputTexture", 0 );

	FFGLTexCoords maxCoords = GetMaxGLTexCoords( *pGL->inputTextures[ 0 ] );
	shader.Set( "MaxUV", maxCoords.s, maxCoords.t );

	const float pi = 3.14159265359f;

	float dotSize = 4.0f + params[ PT_DOT_SIZE ] * params[ PT_DOT_SIZE ] * 124.0f; // 4 .. 128 px
	shader.Set( "DotSize", dotSize );
	shader.Set( "Angle", params[ PT_ANGLE ] * pi );                                // 0 .. 180 deg
	shader.Set( "Softness", params[ PT_SOFTNESS ] );
	shader.Set( "Gain", params[ PT_GAIN ] * 2.0f );                                // 0 .. 2
	shader.Set( "Invert", params[ PT_INVERT ] > 0.5f ? 1.0f : 0.0f );
	shader.Set( "SourceColor", params[ PT_SOURCE_COLOR ] > 0.5f ? 1.0f : 0.0f );
	shader.Set( "DotColor", params[ PT_DOT_R ], params[ PT_DOT_G ], params[ PT_DOT_B ] );
	shader.Set( "BgColor", params[ PT_BG_R ], params[ PT_BG_G ], params[ PT_BG_B ] );
	shader.Set( "RampAmount", params[ PT_RAMP_AMOUNT ] );
	shader.Set( "RampAngle", params[ PT_RAMP_ANGLE ] * 2.0f * pi );
	shader.Set( "MixAmount", params[ PT_MIX ] );

	quad.Draw();

	return FF_SUCCESS;
}

FFResult Halftone::DeInitGL()
{
	shader.FreeGLResources();
	quad.Release();

	return FF_SUCCESS;
}

FFResult Halftone::SetFloatParameter( unsigned int index, float value )
{
	if( index >= PT_COUNT )
		return FF_FAIL;

	params[ index ] = value;
	return FF_SUCCESS;
}

float Halftone::GetFloatParameter( unsigned int index )
{
	if( index >= PT_COUNT )
		return 0.0f;

	return params[ index ];
}
