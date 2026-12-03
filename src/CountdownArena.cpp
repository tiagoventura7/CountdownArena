#include "CountdownArena.h"
#include "Platform.h"
#include "Shaders.h"
#include <stb_image.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>

using namespace cda;

static CFFGLPluginInfo PluginInfo(
	PluginFactory< CountdownArena >,                   // Create method
	"CDAR",                                            // Plugin unique ID (4 chars)
	"Countdown Arena",                                 // Plugin name
	2,                                                 // API major version number
	1,                                                 // API minor version number
	1,                                                 // Plugin major version number
	3,                                                 // Plugin minor version number
	FF_SOURCE,                                         // Plugin type
	"Animated countdown / clock with scenes and zero effects",// Plugin description
	"Countdown Arena by Tiago Ventura"                 // About
);

static const int kFloatsPerVertex = 32;

static const char* kModeNames[]      = { "Countdown", "To time", "Stopwatch", "Clock" };
static const char* kFormatNames[]    = { "Auto", "H:MM:SS", "MM:SS", "Seconds", "M:SS.t", "Days" };
static const char* kAfterZeroNames[] = { "Overtime (+0:12)", "Hold 0:00", "Disappear", "Loop" };
static const char* kZeroFxNames[]    = { "None", "Light burst", "Flash", "Transform", "Confetti", "Fireworks", "Scene" };
static const char* kZeroShowNames[]  = { "Text", "Logo", "Text + logo", "Nothing" };
enum
{
	ZS_TEXT = 0,
	ZS_LOGO,
	ZS_BOTH,
	ZS_NOTHING
};


static bool IsDigit( uint32_t c )
{
	return c >= '0' && c <= '9';
}
static float Clamp01( float x )
{
	return x < 0 ? 0 : x > 1 ? 1 : x;
}
static float EaseOutBack( float t )
{
	const float c1 = 1.70158f, c3 = c1 + 1.0f;
	return 1.0f + c3 * std::pow( t - 1.0f, 3.0f ) + c1 * std::pow( t - 1.0f, 2.0f );
}
static RGB Mix( RGB a, RGB b, float t )
{
	return { a.r + ( b.r - a.r ) * t, a.g + ( b.g - a.g ) * t, a.b + ( b.b - a.b ) * t };
}
static RGB Hsv( float h, float s, float v )
{
	h = h - std::floor( h );
	float r = std::fabs( h * 6.0f - 3.0f ) - 1.0f;
	float g = 2.0f - std::fabs( h * 6.0f - 2.0f );
	float b = 2.0f - std::fabs( h * 6.0f - 4.0f );
	r = Clamp01( r ), g = Clamp01( g ), b = Clamp01( b );
	return { v * ( 1.0f + s * ( r - 1.0f ) ), v * ( 1.0f + s * ( g - 1.0f ) ), v * ( 1.0f + s * ( b - 1.0f ) ) };
}

// "Palette" option values: 0 = scene, 1..18 = first palettes, 19 = Custom (kept from v1.0 so saved
// compositions still work), 20.. = palettes added later.
static const int kFirstPalettes = 18;
static const int kCustomValue   = 19;
static int PaletteValue( int paletteIndex )
{
	return paletteIndex < kFirstPalettes ? paletteIndex + 1 : paletteIndex + 2;
}
static int PaletteIndexFromValue( int v )// -1 = scene, -2 = custom
{
	if( v <= 0 )
		return -1;
	if( v == kCustomValue )
		return -2;
	int i = v <= kFirstPalettes ? v - 1 : v - 2;
	return i >= 0 && i < kPaletteCount ? i : -1;
}

/// Replaces {ano} / {year} with a year.
static std::string ExpandYear( std::string s, int year )
{
	for( const char* key : { "{ano}", "{ANO}", "{year}", "{YEAR}" } )
	{
		size_t p;
		while( ( p = s.find( key ) ) != std::string::npos )
			s.replace( p, std::strlen( key ), std::to_string( year ) );
	}
	return s;
}

// ---------------------------------------------------------------------------

CountdownArena::CountdownArena()
{
	SetMinInputs( 0 );
	SetMaxInputs( 0 );

	auto evt = [ & ]( Param p, const char* name, const char* group ) {
		SetParamInfo( p, name, FF_TYPE_EVENT, false );
		SetParamGroup( p, group );
	};
	auto boolean = [ & ]( Param p, const char* name, bool def, const char* group ) {
		SetParamInfo( p, name, FF_TYPE_BOOLEAN, def );
		SetParamGroup( p, group );
		values[ p ] = def ? 1.0f : 0.0f;
	};
	auto range = [ & ]( Param p, const char* name, float def, float lo, float hi, const char* group, bool integer = false ) {
		SetParamInfo( p, name, integer ? FF_TYPE_INTEGER : FF_TYPE_STANDARD, def );
		SetParamRange( p, lo, hi );
		SetParamGroup( p, group );
		values[ p ] = def;
	};
	auto text = [ & ]( Param p, const char* name, const char* def, const char* group ) {
		SetParamInfo( p, name, FF_TYPE_TEXT, def );
		SetParamGroup( p, group );
		texts[ p ] = def;
	};
	auto option = [ & ]( Param p, const char* name, const std::vector< std::string >& items, int def, const char* group ) {
		SetOptionParamInfo( p, name, (unsigned int)items.size(), (float)def );
		for( size_t i = 0; i < items.size(); ++i )
			SetParamElementInfo( p, (unsigned int)i, items[ i ].c_str(), (float)i );
		SetParamGroup( p, group );
		values[ p ] = (float)def;
	};
	auto color = [ & ]( Param h, const char* name, float hv, float sv, float bv, const char* group ) {
		SetParamInfo( h, name, FF_TYPE_HUE, hv );
		SetParamInfo( h + 1, "Saturation", FF_TYPE_SATURATION, sv );
		SetParamInfo( h + 2, "Brightness", FF_TYPE_BRIGHTNESS, bv );
		for( unsigned i = 0; i < 3; ++i )
			SetParamGroup( h + i, group );
		values[ h ] = hv, values[ h + 1 ] = sv, values[ h + 2 ] = bv;
	};
	auto list = []( const char* const* names, int n, const char* first ) {
		std::vector< std::string > v;
		if( first )
			v.push_back( first );
		for( int i = 0; i < n; ++i )
			v.push_back( names[ i ] );
		return v;
	};

	const char* gCtl  = "Control";
	const char* gTime = "Time";
	const char* gLook = "Look";
	const char* gText = "Text";
	const char* gDram = "Drama";
	const char* gZero = "At zero";
	const char* gMsg  = "Messages";

	evt( P_START_PAUSE, "Start/Pause", gCtl );
	evt( P_RESTART, "Restart", gCtl );
	evt( P_PLUS_MIN, "+1 min", gCtl );
	evt( P_MINUS_MIN, "-1 min", gCtl );
	evt( P_REHEARSE, "Rehearse End", gCtl );
	evt( P_SURPRISE, "Surprise", gCtl );
	boolean( P_AUTO_START, "Auto Start", true, gCtl );
	boolean( P_RESTART_ON_SHOW, "Restart On Show", false, gCtl );

	option( P_MODE, "Mode", list( kModeNames, MODE_COUNT, nullptr ), MODE_COUNTDOWN, gTime );
	range( P_HOURS, "Hours", 0, 0, 99, gTime, true );
	range( P_MINUTES, "Minutes", 5, 0, 59, gTime, true );
	range( P_SECONDS, "Seconds", 0, 0, 59, gTime, true );
	text( P_TARGET, "Target Time", "19:30", gTime );
	option( P_FORMAT, "Format", list( kFormatNames, FMT_COUNT, nullptr ), FMT_AUTO, gTime );
	boolean( P_LEADING_ZERO, "Leading Zero", false, gTime );
	option( P_AFTER_ZERO, "After Zero", list( kAfterZeroNames, AFTER_COUNT, nullptr ), AFTER_OVERTIME, gTime );
	boolean( P_ZERO_ON_BEAT, "Zero On Beat", false, gTime );

	{
		std::vector< std::string > scenes;
		for( int i = 0; i < kSceneCount; ++i )
			scenes.push_back( kScenes[ i ].name );
		option( P_SCENE, "Scene", scenes, 0, gLook );
		SetOptionParamInfo( P_PALETTE, "Palette", (unsigned int)kPaletteCount + 2, 0.0f );
		SetParamElementInfo( P_PALETTE, 0, "Scene", 0.0f );
		for( int i = 0; i < kPaletteCount; ++i )
			SetParamElementInfo( P_PALETTE, (unsigned int)i + 1, kPalettes[ i ].name, (float)PaletteValue( i ) );
		SetParamElementInfo( P_PALETTE, (unsigned int)kPaletteCount + 1, "Custom", (float)kCustomValue );
		SetParamGroup( P_PALETTE, gLook );
		values[ P_PALETTE ] = 0.0f;
	}
	color( P_CUSTOM_HUE, "Custom Color", 0.55f, 0.8f, 1.0f, gLook );
	option( P_STYLE, "Number Style", list( kStyleNames, STYLE_COUNT, "Scene" ), 0, gLook );
	option( P_TRANSITION, "Transition", list( kTransitionNames, TR_COUNT, "Scene" ), 0, gLook );
	{
		std::vector< std::string > bgs = { "Scene", "Solid color", "Transparent" };
		for( int i = 1; i < BG_COUNT; ++i )
			bgs.push_back( kBackgroundNames[ i ] );
		option( P_BACKGROUND, "Background", bgs, 0, gLook );
	}
	color( P_BG_HUE, "Bg Color", 0.0f, 0.0f, 0.0f, gLook );
	range( P_BG_BRIGHTNESS, "Bg Brightness", 1.0f, 0.0f, 2.0f, gLook );
	range( P_BG_SPEED, "Bg Speed", 1.0f, 0.0f, 3.0f, gLook );
	range( P_SIZE, "Size", 0.42f, 0.05f, 1.0f, gLook );
	range( P_POS_X, "Position X", 0.0f, -1.0f, 1.0f, gLook );
	range( P_POS_Y, "Position Y", 0.0f, -1.0f, 1.0f, gLook );
	range( P_GLOW, "Glow", 1.0f, 0.0f, 3.0f, gLook );

	text( P_NUMBER_FONT, "Number Font", "", gText );
	text( P_TEXT_FONT, "Text Font", "", gText );
	text( P_ZERO_FONT, "Zero Font", "", gText );
	text( P_LABEL_ABOVE, "Above Numbers", "", gText );
	text( P_LABEL_BELOW, "Below Numbers", "", gText );
	range( P_LABEL_SIZE, "Label Size", 0.22f, 0.05f, 0.8f, gText );

	range( P_TENSION, "Tension", 0.6f, 0.0f, 1.0f, gDram );
	range( P_TENSION_START, "Tension Start", 60, 5, 600, gDram, true );
	boolean( P_LAST10, "Last 10 s", true, gDram );
	range( P_SHAKE, "Shake", 0.5f, 0.0f, 1.0f, gDram );

	{
		// "Scene" first; values stay compatible with v1.0 (0..4).
		const int order[] = { FX_SCENE, FX_NONE, FX_BURST, FX_FLASH, FX_TRANSFORM, FX_CONFETTI, FX_FIREWORKS };
		SetOptionParamInfo( P_ZERO_FX, "Zero Effect", FX_COUNT, (float)FX_SCENE );
		for( int i = 0; i < FX_COUNT; ++i )
			SetParamElementInfo( P_ZERO_FX, (unsigned int)i, kZeroFxNames[ order[ i ] ], (float)order[ i ] );
		SetParamGroup( P_ZERO_FX, gZero );
		values[ P_ZERO_FX ] = (float)FX_SCENE;
	}
	option( P_ZERO_SHOW, "Zero Shows", list( kZeroShowNames, 4, nullptr ), ZS_TEXT, gZero );
	text( P_ZERO_TEXT, "Zero Text", "AGORA!", gZero );
	SetFileParamInfo( P_LOGO, "Logo (PNG)", { "png", "jpg", "jpeg" }, "" );
	SetParamGroup( P_LOGO, gZero );
	range( P_ZERO_HOLD, "Zero Hold", 10, 0, 120, gZero, true );

	text( P_MSG1, "Message 1", "", gMsg );
	text( P_MSG1_AT, "Message 1 At", "1:00", gMsg );
	text( P_MSG2, "Message 2", "", gMsg );
	text( P_MSG2_AT, "Message 2 At", "0:30", gMsg );
	text( P_MSG3, "Message 3", "", gMsg );
	text( P_MSG3_AT, "Message 3 At", "0:15", gMsg );
	range( P_MSG_DURATION, "Message Time", 6, 1, 60, gMsg, true );

	option( P_PROGRESS, "Progress", { "Scene", "None", "Ring", "Bar" }, 0, gLook );
	option( P_START_ON_TRIGGER, "Start On Trigger", { "Off", "Restart", "Resume" }, 1, gCtl );
	range( P_LOGO_SIZE, "Logo Size", 1.0f, 0.1f, 3.0f, gZero );

	rng = (unsigned int)( NowEpoch() * 1000.0 );
	Log( "Countdown Arena %s instance created", CDA_VERSION );
}

CountdownArena::~CountdownArena() = default;

// ---------------------------------------------------------------------------
// Parameters
// ---------------------------------------------------------------------------

FFResult CountdownArena::SetFloatParameter( unsigned int index, float value )
{
	if( index >= P_COUNT )
		return FF_FAIL;
	float old = values[ index ];
	values[ index ] = value;
	bool rising = value > 0.5f && old <= 0.5f;
	switch( index )
	{
	case P_START_PAUSE: if( rising ) ++pendingStartPause; break;
	case P_RESTART: if( rising ) ++pendingRestart; break;
	case P_PLUS_MIN: if( rising ) ++pendingPlus; break;
	case P_MINUS_MIN: if( rising ) ++pendingMinus; break;
	case P_REHEARSE: if( rising ) ++pendingRehearse; break;
	case P_SURPRISE: if( rising ) ++pendingSurprise; break;
	default: break;
	}
	return FF_SUCCESS;
}

float CountdownArena::GetFloatParameter( unsigned int index )
{
	return index < P_COUNT ? values[ index ] : 0.0f;
}

FFResult CountdownArena::SetTextParameter( unsigned int index, const char* value )
{
	if( index >= P_COUNT )
		return FF_FAIL;
	std::lock_guard< std::mutex > lock( paramMutex );
	texts[ index ] = value ? value : "";
	if( index == P_LOGO && texts[ index ] != logoPath )
	{
		logoPath = texts[ index ];
		logoPixels.clear();
		logoW = logoH = 0;
		if( !logoPath.empty() )
		{
			std::vector< unsigned char > file;
			int n = 0;
			unsigned char* px = nullptr;
			if( ReadFile( logoPath, file ) )
				px = stbi_load_from_memory( file.data(), (int)file.size(), &logoW, &logoH, &n, 4 );
			if( px )
			{
				logoPixels.assign( px, px + (size_t)logoW * logoH * 4 );
				stbi_image_free( px );
				Log( "logo %s: %dx%d", logoPath.c_str(), logoW, logoH );
			}
			else
			{
				logoW = logoH = 0;
				Log( "logo %s could not be loaded", logoPath.c_str() );
			}
		}
		logoDirty = true;
	}
	return FF_SUCCESS;
}

char* CountdownArena::GetTextParameter( unsigned int index )
{
	if( index >= P_COUNT )
		return (char*)"";
	return const_cast< char* >( texts[ index ].c_str() );
}

char* CountdownArena::GetParameterDisplay( unsigned int index )
{
	char buf[ 64 ];
	switch( index )
	{
	case P_HOURS: std::snprintf( buf, sizeof( buf ), "%d h", (int)std::lround( values[ index ] ) ); break;
	case P_MINUTES: std::snprintf( buf, sizeof( buf ), "%d min", (int)std::lround( values[ index ] ) ); break;
	case P_SECONDS:
	case P_TENSION_START:
	case P_MSG_DURATION: std::snprintf( buf, sizeof( buf ), "%d s", (int)std::lround( values[ index ] ) ); break;
	case P_ZERO_HOLD:
		if( values[ index ] < 0.5f )
			std::snprintf( buf, sizeof( buf ), "forever" );
		else
			std::snprintf( buf, sizeof( buf ), "%d s", (int)std::lround( values[ index ] ) );
		break;
	case P_SIZE:
	case P_LABEL_SIZE:
	case P_TENSION:
	case P_SHAKE:
	case P_BG_BRIGHTNESS:
	case P_GLOW: std::snprintf( buf, sizeof( buf ), "%d%%", (int)std::lround( values[ index ] * 100.0f ) ); break;
	case P_BG_SPEED: std::snprintf( buf, sizeof( buf ), "%.2fx", values[ index ] ); break;
	case P_POS_X:
	case P_POS_Y: std::snprintf( buf, sizeof( buf ), "%+.2f", values[ index ] ); break;
	case P_MODE: std::snprintf( buf, sizeof( buf ), "%s", kModeNames[ std::clamp( (int)std::lround( values[ index ] ), 0, MODE_COUNT - 1 ) ] ); break;
	case P_FORMAT: std::snprintf( buf, sizeof( buf ), "%s", kFormatNames[ std::clamp( (int)std::lround( values[ index ] ), 0, FMT_COUNT - 1 ) ] ); break;
	case P_AFTER_ZERO: std::snprintf( buf, sizeof( buf ), "%s", kAfterZeroNames[ std::clamp( (int)std::lround( values[ index ] ), 0, AFTER_COUNT - 1 ) ] ); break;
	case P_ZERO_FX: std::snprintf( buf, sizeof( buf ), "%s", kZeroFxNames[ std::clamp( (int)std::lround( values[ index ] ), 0, FX_COUNT - 1 ) ] ); break;
	case P_ZERO_SHOW: std::snprintf( buf, sizeof( buf ), "%s", kZeroShowNames[ std::clamp( (int)std::lround( values[ index ] ), 0, 3 ) ] ); break;
	case P_LOGO_SIZE: std::snprintf( buf, sizeof( buf ), "%d%%", (int)std::lround( values[ index ] * 100.0f ) ); break;
	case P_START_ON_TRIGGER:
	{
		static const char* n[] = { "Off", "Restart", "Resume" };
		std::snprintf( buf, sizeof( buf ), "%s", n[ std::clamp( (int)std::lround( values[ index ] ), 0, 2 ) ] );
		break;
	}
	case P_PROGRESS:
	{
		static const char* n[] = { "Scene", "None", "Ring", "Bar" };
		std::snprintf( buf, sizeof( buf ), "%s", n[ std::clamp( (int)std::lround( values[ index ] ), 0, 3 ) ] );
		break;
	}
	case P_SCENE: std::snprintf( buf, sizeof( buf ), "%s", CurrentScene().name ); break;
	case P_PALETTE:
	{
		int p = (int)std::lround( values[ index ] );
		int i = PaletteIndexFromValue( p );
		std::snprintf( buf, sizeof( buf ), "%s", i == -1 ? "Scene" : i == -2 ? "Custom" : kPalettes[ i ].name );
		break;
	}
	case P_STYLE:
	{
		int p = (int)std::lround( values[ index ] );
		std::snprintf( buf, sizeof( buf ), "%s", p <= 0 ? "Scene" : kStyleNames[ std::min( p - 1, STYLE_COUNT - 1 ) ] );
		break;
	}
	case P_TRANSITION:
	{
		int p = (int)std::lround( values[ index ] );
		std::snprintf( buf, sizeof( buf ), "%s", p <= 0 ? "Scene" : kTransitionNames[ std::min( p - 1, TR_COUNT - 1 ) ] );
		break;
	}
	case P_BACKGROUND:
	{
		int p = (int)std::lround( values[ index ] );
		std::snprintf( buf, sizeof( buf ), "%s", p <= 0 ? "Scene" : p == 1 ? "Solid color" : p == 2 ? "Transparent" : kBackgroundNames[ std::min( p - 2, BG_COUNT - 1 ) ] );
		break;
	}
	default: return CFFGLPlugin::GetParameterDisplay( index );
	}
	displayBuf = buf;
	return const_cast< char* >( displayBuf.c_str() );
}

std::string CountdownArena::Str( unsigned int index )
{
	std::lock_guard< std::mutex > lock( paramMutex );
	return texts[ index ];
}

// ---------------------------------------------------------------------------
// Looks
// ---------------------------------------------------------------------------

int CountdownArena::SceneIndex() const
{
	return std::clamp( (int)std::lround( values[ P_SCENE ] ), 0, kSceneCount - 1 );
}
const Scene& CountdownArena::CurrentScene() const
{
	return kScenes[ SceneIndex() ];
}
int CountdownArena::CurrentStyle() const
{
	int s = (int)std::lround( values[ P_STYLE ] );
	return s <= 0 ? CurrentScene().style : std::clamp( s - 1, 0, STYLE_COUNT - 1 );
}
int CountdownArena::CurrentTransition() const
{
	int t = (int)std::lround( values[ P_TRANSITION ] );
	return t <= 0 ? CurrentScene().transition : std::clamp( t - 1, 0, TR_COUNT - 1 );
}
int CountdownArena::CurrentBackground() const
{
	int b = (int)std::lround( values[ P_BACKGROUND ] );
	if( b <= 0 )
		return CurrentScene().background;
	if( b == 1 )
		return BG_SOLID;
	if( b == 2 )
		return -1;
	return std::clamp( b - 2, 1, BG_COUNT - 1 );
}
CountdownArena::Colors CountdownArena::CurrentColors() const
{
	int p = PaletteIndexFromValue( (int)std::lround( values[ P_PALETTE ] ) );
	if( p >= 0 )
	{
		const Palette& pal = kPalettes[ p ];
		return { pal.a, pal.b, pal.c, pal.d };
	}
	if( p == -2 )
	{
		float h = values[ P_CUSTOM_HUE ], s = values[ P_CUSTOM_SAT ], v = values[ P_CUSTOM_BRI ];
		return { Hsv( h, s * 0.75f, v ), Hsv( h + 0.07f, std::min( 1.0f, s * 1.1f ), v * 0.7f ), Hsv( h - 0.02f, s, v ),
			     Hsv( h, s * 0.6f, 0.06f ) };
	}
	const Palette& pal = kPalettes[ CurrentScene().palette ];
	return { pal.a, pal.b, pal.c, pal.d };
}
double CountdownArena::DurationSeconds() const
{
	return std::lround( values[ P_HOURS ] ) * 3600.0 + std::lround( values[ P_MINUTES ] ) * 60.0 + std::lround( values[ P_SECONDS ] );
}

// ---------------------------------------------------------------------------
// GL lifetime
// ---------------------------------------------------------------------------

FFResult CountdownArena::InitGL( const FFGLViewportStruct* vp )
{
	progText = BuildProgram( "text", kTextVS, kTextFS );
	progDown = BuildProgram( "down", kFullscreenVS, kDownFS );
	progBlur = BuildProgram( "blur", kFullscreenVS, kBlurFS );
	progComp = BuildProgram( "composite", kFullscreenVS, kCompositeFS );
	if( !progText || !progDown || !progBlur || !progComp )
	{
		DeInitGL();
		return FF_FAIL;
	}
	glGenVertexArrays( 1, &vao );
	glGenBuffers( 1, &vbo );
	glBindVertexArray( vao );
	glBindBuffer( GL_ARRAY_BUFFER, vbo );
	for( GLuint i = 0; i < 8; ++i )
	{
		glEnableVertexAttribArray( i );
		glVertexAttribPointer( i, 4, GL_FLOAT, GL_FALSE, kFloatsPerVertex * sizeof( float ), (void*)( i * 4 * sizeof( float ) ) );
	}
	glBindVertexArray( 0 );
	glBindBuffer( GL_ARRAY_BUFFER, 0 );
	glGenVertexArrays( 1, &emptyVao );
	return CFFGLPlugin::InitGL( vp );
}

FFResult CountdownArena::DeInitGL()
{
	for( GLuint* p : { &progText, &progDown, &progBlur, &progComp } )
		if( *p )
			glDeleteProgram( *p ), *p = 0;
	if( vao )
		glDeleteVertexArrays( 1, &vao ), vao = 0;
	if( emptyVao )
		glDeleteVertexArrays( 1, &emptyVao ), emptyVao = 0;
	if( vbo )
		glDeleteBuffers( 1, &vbo ), vbo = 0;
	if( logoTex )
		glDeleteTextures( 1, &logoTex ), logoTex = 0;
	logoDirty = true;
	numberFont.ReleaseGL();
	textFont.ReleaseGL();
	zeroFont.ReleaseGL();
	textRT.Release();
	bloomA.Release();
	bloomB.Release();
	bloom2A.Release();
	bloom2B.Release();
	return FF_SUCCESS;
}

// ---------------------------------------------------------------------------
// Fonts / logo
// ---------------------------------------------------------------------------

void CountdownArena::UpdateFonts()
{
	const Scene& sc = CurrentScene();
	std::string nf = Str( P_NUMBER_FONT ), tf = Str( P_TEXT_FONT ), zf = Str( P_ZERO_FONT );
	std::string sceneKey = std::to_string( SceneIndex() ) + "|";

	std::string key = sceneKey + nf;
	if( key != numberFontKey )
	{
		numberFontKey = key;
		std::vector< std::string > c;
		if( !nf.empty() )
			c.push_back( nf );
		c.insert( c.end(), sc.numberFonts.begin(), sc.numberFonts.end() );
		numberFont.Load( c );
		cells.clear();// glyphs belong to the old font
		shownNumbers.clear();
	}
	key = sceneKey + tf;
	if( key != textFontKey )
	{
		textFontKey = key;
		std::vector< std::string > c;
		if( !tf.empty() )
			c.push_back( tf );
		c.insert( c.end(), sc.textFonts.begin(), sc.textFonts.end() );
		c.insert( c.end(), kTextDefault.begin(), kTextDefault.end() );
		textFont.Load( c );
	}
	key = sceneKey + zf + "|" + nf;
	if( key != zeroFontKey )
	{
		zeroFontKey = key;
		std::vector< std::string > c;
		if( !zf.empty() )
			c.push_back( zf );
		if( !nf.empty() )
			c.push_back( nf );
		c.insert( c.end(), sc.numberFonts.begin(), sc.numberFonts.end() );
		zeroFont.Load( c );
	}
}

void CountdownArena::UpdateLogo()
{
	std::lock_guard< std::mutex > lock( paramMutex );
	if( !logoDirty )
		return;
	logoDirty = false;
	if( logoPixels.empty() )
	{
		if( logoTex )
			glDeleteTextures( 1, &logoTex ), logoTex = 0;
		logoTexW = logoTexH = 0;
		return;
	}
	if( !logoTex )
		glGenTextures( 1, &logoTex );
	glBindTexture( GL_TEXTURE_2D, logoTex );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );
	glPixelStorei( GL_UNPACK_ALIGNMENT, 1 );
	glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA8, logoW, logoH, 0, GL_RGBA, GL_UNSIGNED_BYTE, logoPixels.data() );
	glPixelStorei( GL_UNPACK_ALIGNMENT, 4 );
	glGenerateMipmap( GL_TEXTURE_2D );
	glBindTexture( GL_TEXTURE_2D, 0 );
	logoTexW = logoW;
	logoTexH = logoH;
}

// ---------------------------------------------------------------------------
// Events
// ---------------------------------------------------------------------------

void CountdownArena::HandleEvents( double now )
{
	while( pendingRestart > 0 )
	{
		--pendingRestart;
		rehearsing = false;
		timer.Restart();
		for( double& m : msgStart )
			m = -1e9;
	}
	while( pendingStartPause > 0 )
	{
		--pendingStartPause;
		if( !rehearsing )
			timer.StartPause();
	}
	while( pendingPlus > 0 )
	{
		--pendingPlus;
		timer.AddSeconds( 60 );
	}
	while( pendingMinus > 0 )
	{
		--pendingMinus;
		timer.AddSeconds( -60 );
	}
	while( pendingRehearse > 0 )
	{
		--pendingRehearse;
		rehearsing = !rehearsing;
		if( rehearsing )
		{
			rehearsal.SetMode( MODE_COUNTDOWN );
			rehearsal.SetAutoStart( true );
			rehearsal.SetDuration( 15.0 );
			rehearsal.Restart();
		}
	}
	while( pendingSurprise > 0 )
	{
		--pendingSurprise;
		rng = rng * 1664525u + 1013904223u;
		int s = (int)( ( rng >> 8 ) % ( kSceneCount - 1 ) );
		if( s >= SceneIndex() )
			++s;
		rng = rng * 1664525u + 1013904223u;
		int p = PaletteValue( (int)( ( rng >> 8 ) % kPaletteCount ) );
		values[ P_SCENE ]   = (float)s;
		values[ P_PALETTE ] = ( rng >> 20 ) % 3 == 0 ? 0.0f : (float)p;// sometimes keep the scene's own palette
		RaiseParamEvent( P_SCENE, FF_EVENT_FLAG_VALUE );
		RaiseParamEvent( P_PALETTE, FF_EVENT_FLAG_VALUE );
	}
	(void)now;
}

// ---------------------------------------------------------------------------
// Layout
// ---------------------------------------------------------------------------

void CountdownArena::UpdateCells( const std::string& text, double now )
{
	if( text == shownNumbers )
		return;
	std::vector< uint32_t > cps = DecodeUtf8( text );
	std::vector< CellState > next( cps.size() );
	size_t n = cps.size(), o = cells.size();
	for( size_t i = 0; i < n; ++i )
	{
		CellState c;
		size_t fromRight = n - 1 - i;
		if( fromRight < o )
			c = cells[ o - 1 - fromRight ];
		else
			c.cur = ' ';
		if( c.cur != cps[ i ] )
		{
			c.prev    = c.cur;
			c.cur     = cps[ i ];
			c.changed = shownNumbers.empty() ? -1e9 : now;// no transition on the very first frame
		}
		next[ i ] = c;
	}
	cells        = std::move( next );
	shownNumbers = text;
}

void CountdownArena::EmitQuad( std::vector< float >& v, const Glyph& ga, float gax, const Glyph& gb, float gbx, float cx0, float cy0,
                               float cx1, float cy1, float margin, float emPx, float originX, float baseline, const Xform& xf,
                               float t, int transition, float alpha, float seed, bool card, float bright )
{
	float planeA[ 4 ] = { 0, 0, 0, 0 }, uvA[ 4 ] = { 0, 0, 0, 0 };
	float planeB[ 4 ] = { 0, 0, 0, 0 }, uvB[ 4 ] = { 0, 0, 0, 0 };
	if( !ga.empty )
	{
		planeA[ 0 ] = gax + ga.pl, planeA[ 1 ] = ga.pb, planeA[ 2 ] = gax + ga.pr, planeA[ 3 ] = ga.pt;
		uvA[ 0 ] = ga.u0, uvA[ 1 ] = ga.v0, uvA[ 2 ] = ga.u1, uvA[ 3 ] = ga.v1;
	}
	if( !gb.empty )
	{
		planeB[ 0 ] = gbx + gb.pl, planeB[ 1 ] = gb.pb, planeB[ 2 ] = gbx + gb.pr, planeB[ 3 ] = gb.pt;
		uvB[ 0 ] = gb.u0, uvB[ 1 ] = gb.v0, uvB[ 2 ] = gb.u1, uvB[ 3 ] = gb.v1;
	}
	if( ga.empty && gb.empty && !card )
		return;

	float x0 = cx0 - margin, x1 = cx1 + margin, y0 = cy0 - margin, y1 = cy1 + margin;
	const float corners[ 6 ][ 2 ] = { { x0, y0 }, { x1, y0 }, { x1, y1 }, { x0, y0 }, { x1, y1 }, { x0, y1 } };
	for( const auto& c : corners )
	{
		float px = originX + c[ 0 ] * emPx;
		float py = baseline + c[ 1 ] * emPx;
		px       = xf.cx + ( px - xf.cx ) * xf.scale + xf.ox;
		py       = xf.cy + ( py - xf.cy ) * xf.scale + xf.oy;
		float vert[ kFloatsPerVertex ] = { px, py, c[ 0 ], c[ 1 ], cx0, cy0, cx1, cy1,
			                               planeA[ 0 ], planeA[ 1 ], planeA[ 2 ], planeA[ 3 ], uvA[ 0 ], uvA[ 1 ], uvA[ 2 ], uvA[ 3 ],
			                               planeB[ 0 ], planeB[ 1 ], planeB[ 2 ], planeB[ 3 ], uvB[ 0 ], uvB[ 1 ], uvB[ 2 ], uvB[ 3 ],
			                               t, (float)transition, alpha, seed, card ? 1.0f : 0.0f, bright, 0, 0 };
		v.insert( v.end(), vert, vert + kFloatsPerVertex );
	}
}

float CountdownArena::LayoutNumbers( std::vector< float >& v, FontAtlas& f, float emPx, float originX, float baseline, const Xform& xf,
                                     float alpha, int transition, float transDur, bool cards, double now, bool dryRun, float* outWidthEm )
{
	const float gap = cards ? 0.1f : 0.0f;
	const float y0 = cards ? -0.2f : -0.14f, y1 = f.digitTop + ( cards ? 0.2f : 0.14f );
	// widths
	float total = 0;
	std::vector< float > widths( cells.size() );
	for( size_t i = 0; i < cells.size(); ++i )
	{
		uint32_t c = cells[ i ].cur;
		float w;
		if( IsDigit( c ) )
			w = f.digitAdvance * ( cards ? 1.12f : 1.0f );
		else
		{
			Glyph g = f.Get( c );
			w       = g.advance * ( cards ? 1.25f : 1.0f );
			if( c == ' ' )
				w *= 0.6f;
		}
		widths[ i ] = w;
		total += w + ( i ? gap : 0.0f );
	}
	if( outWidthEm )
		*outWidthEm = total;
	if( dryRun )
		return total;

	float x = 0;
	for( size_t i = 0; i < cells.size(); ++i )
	{
		const CellState& c = cells[ i ];
		float w            = widths[ i ];
		Glyph gb           = f.Get( c.cur );
		Glyph ga           = f.Get( c.prev );
		float t            = transDur > 0 ? (float)( ( now - c.changed ) / transDur ) : 1.0f;
		if( c.prev == c.cur )
			t = 1.0f;
		t                  = Clamp01( t );
		bool card          = cards && ( IsDigit( c.cur ) || ( t < 1.0f && IsDigit( c.prev ) ) );
		int tr             = transition;
		if( tr == TR_FLIP && !card && !( IsDigit( c.cur ) && IsDigit( c.prev ) ) )
			tr = TR_FADE;
		float margin = ( tr == TR_PARTICLES || tr == TR_ZOOM || tr == TR_MELT ) && t < 1.0f ? w * 0.45f : 0.02f;
		float seed   = (float)i * 7.13f + (float)std::fmod( c.changed, 13.0 );
		EmitQuad( v, ga, x + ( w - ga.advance ) * 0.5f, gb, x + ( w - gb.advance ) * 0.5f, x, y0, x + w, y1, margin, emPx, originX,
		          baseline, xf, t, tr, alpha, seed, card, 1.0f );
		x += w + gap;
	}
	return total;
}

float CountdownArena::LayoutText( std::vector< float >& v, FontAtlas& f, const std::string& text, float emPx, float cx, float baseline,
                                  const Xform& xf, float alpha )
{
	std::vector< uint32_t > cps = DecodeUtf8( text );
	float width = 0;
	for( size_t i = 0; i < cps.size(); ++i )
		width += f.Get( cps[ i ] ).advance + ( i + 1 < cps.size() ? f.Kern( cps[ i ], cps[ i + 1 ] ) : 0.0f );
	if( alpha <= 0.0f )
		return width;
	float originX = cx - width * emPx * 0.5f;
	float x       = 0;
	for( size_t i = 0; i < cps.size(); ++i )
	{
		Glyph g = f.Get( cps[ i ] );
		EmitQuad( v, g, x, g, x, x, f.descent, x + std::max( g.advance, 0.01f ), f.ascent, 0.02f, emPx, originX, baseline, xf, 1.0f, TR_NONE,
		          alpha, 0, false, 1.0f );
		x += g.advance + ( i + 1 < cps.size() ? f.Kern( cps[ i ], cps[ i + 1 ] ) : 0.0f );
	}
	return width;
}

static RGB gColA, gColB, gColC;
static float gTime;

void CountdownArena::DrawBatch( const std::vector< float >& v, GLuint texture, int style, bool image )
{
	if( v.empty() || !texture )
		return;
	glUseProgram( progText );
	glUniform2f( glGetUniformLocation( progText, "uViewport" ), (float)textRT.w, (float)textRT.h );
	glUniform1i( glGetUniformLocation( progText, "uAtlas" ), 0 );
	glUniform1i( glGetUniformLocation( progText, "uStyle" ), style );
	glUniform1i( glGetUniformLocation( progText, "uImage" ), image ? 1 : 0 );
	glUniform3f( glGetUniformLocation( progText, "uColA" ), gColA.r, gColA.g, gColA.b );
	glUniform3f( glGetUniformLocation( progText, "uColB" ), gColB.r, gColB.g, gColB.b );
	glUniform3f( glGetUniformLocation( progText, "uColC" ), gColC.r, gColC.g, gColC.b );
	glUniform1f( glGetUniformLocation( progText, "uTime" ), gTime );
	glUniform1f( glGetUniformLocation( progText, "uSpreadEm" ), FontAtlas::SpreadEm() );
	glActiveTexture( GL_TEXTURE0 );
	glBindTexture( GL_TEXTURE_2D, texture );
	glBindVertexArray( vao );
	glBindBuffer( GL_ARRAY_BUFFER, vbo );
	glBufferData( GL_ARRAY_BUFFER, (GLsizeiptr)( v.size() * sizeof( float ) ), v.data(), GL_STREAM_DRAW );
	glDrawArrays( GL_TRIANGLES, 0, (GLsizei)( v.size() / kFloatsPerVertex ) );
	glBindVertexArray( 0 );
	glBindBuffer( GL_ARRAY_BUFFER, 0 );
}

// ---------------------------------------------------------------------------
// Frame
// ---------------------------------------------------------------------------

FFResult CountdownArena::ProcessOpenGL( ProcessOpenGLStruct* pGL )
{
	GLuint hostFBO = pGL ? pGL->HostFBO : 0;
	const int W    = (int)currentViewport.width;
	const int H    = (int)currentViewport.height;
	if( W <= 0 || H <= 0 || !progText )
		return FF_SUCCESS;

	// ---------------- time ----------------
	const double now = FrameClock();
	double dt        = lastFrame < 0 ? 0.0 : now - lastFrame;
	bool shownAgain  = lastFrame >= 0 && dt > 0.5;// the clip was hidden and is shown again
	lastFrame        = now;
	const double epoch = NowEpoch();

	timer.SetAutoStart( values[ P_AUTO_START ] > 0.5f );
	timer.SetMode( (int)std::lround( values[ P_MODE ] ) );
	timer.SetTarget( Str( P_TARGET ) );
	{
		double d = DurationSeconds();
		if( d != timer.Duration() )
			timer.SetDuration( d );
	}
	// The clip (or its column) was just triggered: first frame, or frames resume after a pause,
	// because Resolume only renders sources whose clip is playing.
	const bool triggered  = firstFrame || shownAgain;
	const int onTrigger   = (int)std::lround( values[ P_START_ON_TRIGGER ] );// 0 off, 1 restart, 2 resume
	if( firstFrame )
	{
		timer.Restart();
		firstFrame = false;
	}
	else if( shownAgain && ( values[ P_RESTART_ON_SHOW ] > 0.5f || onTrigger == 1 ) )
	{
		timer.Restart();
		rehearsing = false;
		dt         = 0;// count from the full duration
		for( double& m : msgStart )
			m = -1e9;
	}
	if( triggered && onTrigger == 2 )
		dt = 0;// "resume": the time the clip was hidden does not count
	if( triggered && onTrigger != 0 )
		timer.Start();
	HandleEvents( now );

	const bool zeroOnBeat = values[ P_ZERO_ON_BEAT ] > 0.5f;
	timer.Update( dt, epoch, bpm, barPhase, zeroOnBeat );
	if( rehearsing )
		rehearsal.Update( dt, epoch, bpm, barPhase, zeroOnBeat );

	const int zeroShow  = (int)std::lround( values[ P_ZERO_SHOW ] );
	int zeroFx          = (int)std::lround( values[ P_ZERO_FX ] );
	if( zeroFx == FX_SCENE || zeroFx < 0 || zeroFx >= FX_COUNT )
		zeroFx = CurrentScene().zeroFx;
	const double hold   = std::lround( values[ P_ZERO_HOLD ] );
	const int afterZero = (int)std::lround( values[ P_AFTER_ZERO ] );
	const bool hasZeroContent = zeroShow != ZS_NOTHING;

	if( rehearsing && rehearsal.Value() < -( hasZeroContent ? ( hold > 0 ? std::min( hold, 6.0 ) : 6.0 ) : 3.0 ) - 1.5 )
		rehearsing = false;

	// loop
	if( !rehearsing && afterZero == AFTER_LOOP && timer.CountsDown() && timer.Value() <= 0 )
	{
		double loopAt = hasZeroContent ? ( hold > 0 ? hold : 5.0 ) : 3.0;
		if( -timer.Value() >= loopAt )
			timer.Restart();
	}

	const Timer& T     = rehearsing ? rehearsal : timer;
	const int mode     = rehearsing ? MODE_COUNTDOWN : T.GetMode();
	const double value = T.Value();
	const int format   = (int)std::lround( values[ P_FORMAT ] );
	const bool lead    = values[ P_LEADING_ZERO ] > 0.5f;

	// scheduled messages
	if( !rehearsing && mode != MODE_CLOCK )
	{
		for( int i = 0; i < 3; ++i )
		{
			if( Str( P_MSG1 + 2 * i ).empty() )
				continue;
			double at = ParseDuration( Str( P_MSG1_AT + 2 * i ) );
			if( at < 0 )
				continue;
			bool crossed = T.CountsDown() ? ( T.PreviousValue() > at && value <= at ) : ( T.PreviousValue() < at && value >= at );
			if( crossed && T.IsRunning() )
			{
				msgStart[ i ] = now;
				msgActive     = i;
			}
		}
	}

	// ---------------- what to show ----------------
	std::string numbers;
	float numbersAlpha = 1.0f;
	bool overtime      = false;
	bool showZero      = false;
	float zeroAlpha    = 0.0f;
	double zt          = -1.0;// seconds since zero
	float fade         = 1.0f;
	double remaining   = 1e9;

	if( mode == MODE_CLOCK )
	{
		long long s = (long long)std::floor( value );
		char buf[ 32 ];
		if( format == FMT_MS )
			std::snprintf( buf, sizeof( buf ), lead ? "%02lld:%02lld" : "%lld:%02lld", s / 3600, ( s / 60 ) % 60 );
		else
			std::snprintf( buf, sizeof( buf ), lead ? "%02lld:%02lld:%02lld" : "%lld:%02lld:%02lld", s / 3600, ( s / 60 ) % 60, s % 60 );
		numbers = buf;
	}
	else if( mode == MODE_STOPWATCH )
		numbers = FormatSeconds( value, format, lead, false );
	else if( mode == MODE_TO_TIME && !T.TargetValid() )
		numbers = "--:--";
	else if( value > 0 )
	{
		numbers   = FormatSeconds( value, format, lead, true );
		remaining = value;
	}
	else
	{
		zt          = -value;
		bool inZero = hasZeroContent && ( hold <= 0 || zt < hold );
		if( inZero )
		{
			numbers      = FormatSeconds( 0, format, lead, true );
			numbersAlpha = 1.0f - Clamp01( (float)zt / 0.3f );
			showZero     = true;
			zeroAlpha    = Clamp01( (float)zt / 0.25f );
			if( hold > 0 && afterZero != AFTER_DISAPPEAR )
				zeroAlpha *= Clamp01( (float)( hold - zt ) / 0.5f );
		}
		else
		{
			double after = hasZeroContent ? zt - hold : zt;
			float in     = hasZeroContent ? Clamp01( (float)after / 0.4f ) : 1.0f;
			switch( afterZero )
			{
			case AFTER_OVERTIME:
				numbers      = "+" + FormatSeconds( zt, format == FMT_MS_TENTHS ? FMT_AUTO : format, lead, false );
				numbersAlpha = in;
				overtime     = true;
				break;
			case AFTER_DISAPPEAR:
				fade = 1.0f - Clamp01( (float)after / 1.0f );
				if( hasZeroContent )
				{
					showZero  = true;
					zeroAlpha = 1.0f;
					numbersAlpha = 0.0f;
				}
				numbers = FormatSeconds( 0, format, lead, true );
				break;
			default:// hold / loop
				numbers      = FormatSeconds( 0, format, lead, true );
				numbersAlpha = in;
				break;
			}
		}
	}

	// {ano}: the year in which zero falls (so "FELIZ {ano}!" says 2027 during the last minutes of 2026)
	int year;
	{
		double when = epoch;
		if( ( mode == MODE_COUNTDOWN || mode == MODE_TO_TIME ) && value > 0 )
			when += value;
		time_t tt = (time_t)when;
		std::tm tmv{};
#ifdef _WIN32
		localtime_s( &tmv, &tt );
#else
		localtime_r( &tt, &tmv );
#endif
		year = tmv.tm_year + 1900;
	}

	// tension / last 10 s
	const bool countingDown = mode == MODE_COUNTDOWN || mode == MODE_TO_TIME;
	float tensionTarget     = 0.0f;
	float pulse = 0.0f, edgePulse = 0.0f, last10 = 0.0f;
	if( countingDown && remaining < 1e8 && T.IsRunning() )
	{
		double tStart     = std::max( 1.0, (double)std::lround( values[ P_TENSION_START ] ) );
		tensionTarget     = values[ P_TENSION ] * Clamp01( (float)( 1.0 - remaining / tStart ) );
		double sinceTick  = std::ceil( remaining - 1e-9 ) - remaining;
		pulse             = tensionTarget * (float)std::exp( -sinceTick * 5.0 );
		if( values[ P_LAST10 ] > 0.5f && remaining <= 10.0 )
		{
			last10    = Clamp01( (float)( 1.0 - remaining / 10.0 ) * 0.85f + 0.15f );
			edgePulse = (float)std::exp( -sinceTick * 4.0 ) * ( 0.35f + 0.65f * last10 );
		}
	}
	tensionSmooth += ( tensionTarget - tensionSmooth ) * (float)std::min( 1.0, dt * 3.0 );
	if( zt >= 0 && zt < 0.1 )
		tensionSmooth = tensionTarget;
	const float tension = tensionSmooth;

	// colours
	Colors col = CurrentColors();
	{
		float w = std::min( 1.0f, tension * 1.1f );
		col.a   = Mix( col.a, { 1.0f, 0.62f, 0.22f }, w );
		col.b   = Mix( col.b, { 1.0f, 0.22f, 0.05f }, w );
		col.c   = Mix( col.c, { 1.0f, 0.35f, 0.08f }, w );
		if( overtime )
		{
			col.a = Mix( col.a, { 1.0f, 0.3f, 0.25f }, 0.7f );
			col.c = Mix( col.c, { 1.0f, 0.15f, 0.1f }, 0.7f );
		}
	}
	gColA = col.a, gColB = col.b, gColC = col.c;
	gTime = (float)now;

	// ---------------- resources ----------------
	UpdateFonts();
	UpdateLogo();
	UpdateCells( numbers, now );

	if( !textRT.Ensure( W, H, GL_RGBA8 ) || !bloomA.Ensure( W / 4, H / 4, GL_RGBA16F ) || !bloomB.Ensure( W / 4, H / 4, GL_RGBA16F ) ||
	    !bloom2A.Ensure( W / 12, H / 12, GL_RGBA16F ) || !bloom2B.Ensure( W / 12, H / 12, GL_RGBA16F ) )
		return FF_FAIL;

	const int style      = CurrentStyle();
	const int transition = CurrentTransition();
	const bool cards     = style == STYLE_FLAP;
	const float interval = format == FMT_MS_TENTHS ? 0.1f : 1.0f;
	const float transDur = std::min( kTransitionTime[ transition ], interval * 0.85f );

	// ---------------- layout ----------------
	const float cx   = W * ( 0.5f + values[ P_POS_X ] * 0.5f );
	const float cy   = H * ( 0.5f + values[ P_POS_Y ] * 0.5f );
	const float y0n  = cards ? -0.2f : -0.14f;
	const float y1n  = numberFont.digitTop + ( cards ? 0.2f : 0.14f );
	const float blockEm = y1n - y0n;

	std::vector< float > dummy, vNum, vLabel, vZero, vLogo;
	float widthEm = 0;
	LayoutNumbers( dummy, numberFont, 1, 0, 0, Xform(), 1, 0, 0, cards, now, true, &widthEm );

	// progress ring / bar
	int progMode = (int)std::lround( values[ P_PROGRESS ] );
	progMode     = progMode <= 0 ? CurrentScene().progress : std::clamp( progMode - 1, 0, 2 );
	float progress = 1.0f;
	if( mode == MODE_CLOCK )
		progress = (float)( std::fmod( value, 60.0 ) / 60.0 );// seconds of the minute
	else if( mode == MODE_STOPWATCH )
		progress = (float)( std::fmod( value, 60.0 ) / 60.0 );
	else if( T.Span() > 0 )
		progress = Clamp01( (float)( std::max( value, 0.0 ) / T.Span() ) );
	const float ringR = std::min( std::max( values[ P_SIZE ] * H * 1.05f, 0.12f * H ), 0.46f * std::min( W, H ) );

	float emTarget = values[ P_SIZE ] * H / blockEm;
	float maxTextW = progMode == PROG_RING ? 2.0f * ringR * 0.74f : 0.94f * W;
	if( progMode == PROG_RING )
		emTarget = std::min( emTarget, ringR * 0.62f / blockEm );
	if( widthEm > 0 && widthEm * emTarget > maxTextW )
		emTarget = maxTextW / widthEm;
	if( emSmooth <= 0 || dt <= 0 || std::fabs( emTarget - emSmooth ) > emSmooth * 0.6f )
		emSmooth = emTarget;
	else
		emSmooth += ( emTarget - emSmooth ) * (float)std::min( 1.0, dt * 6.0 );
	const float em = emSmooth;

	// group transform: last-10 enlarge + shake, tension pulse
	Xform xf;
	xf.cx = cx, xf.cy = cy;
	{
		float maxScale = widthEm > 0 ? ( progMode == PROG_RING ? 2.0f * ringR * 0.8f : 0.985f * W ) / ( widthEm * em ) : 2.0f;
		float s        = 1.0f + 0.22f * last10 + 0.05f * edgePulse + 0.03f * pulse;
		xf.scale       = std::min( s, std::max( 1.0f, maxScale ) );
		float amp      = values[ P_SHAKE ] * last10 * em * 0.035f;
		xf.ox          = amp * (float)( std::sin( now * 41.3 ) * 0.6 + std::sin( now * 23.1 + 1.3 ) * 0.4 );
		xf.oy          = amp * (float)( std::sin( now * 37.7 + 2.1 ) * 0.6 + std::sin( now * 19.9 ) * 0.4 );
		if( zt >= 0 && zeroFx == FX_TRANSFORM )
			xf.scale *= 1.0f + (float)zt * 1.5f;
	}
	const float baseline = cy - em * ( y0n + y1n ) * 0.5f;
	if( numbersAlpha > 0.001f && !numbers.empty() )
		LayoutNumbers( vNum, numberFont, em, cx - widthEm * em * 0.5f, baseline, xf, numbersAlpha, transition, transDur, cards, now, false, nullptr );

	// labels and messages, centred on the numbers
	const float numTop    = cy + blockEm * em * 0.5f * xf.scale;
	const float numBottom = cy - blockEm * em * 0.5f * xf.scale;
	const float capT      = std::max( 0.4f, textFont.digitTop );
	float labelEm         = values[ P_LABEL_SIZE ] * blockEm * em / capT;
	float msgAlpha        = 0.0f;
	std::string msgText;
	if( msgActive >= 0 )
	{
		double since = now - msgStart[ msgActive ];
		double dur   = std::max( 1.0, (double)std::lround( values[ P_MSG_DURATION ] ) );
		if( since < dur )
		{
			msgAlpha = Clamp01( (float)since / 0.4f ) * Clamp01( (float)( dur - since ) / 0.6f );
			msgText  = ExpandYear( Str( P_MSG1 + 2 * msgActive ), year );
		}
		else
			msgActive = -1;
	}
	const float labelAlpha = ( showZero ? 1.0f - zeroAlpha : 1.0f ) * ( overtime ? 0.6f : 1.0f );
	Xform none;
	auto fitEm = [ & ]( FontAtlas& f, const std::string& s, float e ) {
		float w    = LayoutText( dummy, f, s, 1, 0, 0, none, 0 );
		float maxW = progMode == PROG_RING ? std::min( 0.94f * W, 2.0f * ringR * 0.8f ) : 0.94f * W;
		return w > 0 && w * e > maxW ? maxW / w : e;
	};
	{
		std::string above = ExpandYear( Str( P_LABEL_ABOVE ), year );
		if( !above.empty() && labelAlpha > 0 )
		{
			float e = fitEm( textFont, above, labelEm );
			LayoutText( vLabel, textFont, above, e, cx + xf.ox, numTop + e * 0.32f, none, labelAlpha );
		}
		std::string below = ExpandYear( Str( P_LABEL_BELOW ), year );
		float belowY      = numBottom - labelEm * ( 0.32f + capT );
		if( !below.empty() && labelAlpha * ( 1.0f - msgAlpha ) > 0 )
		{
			float e = fitEm( textFont, below, labelEm );
			LayoutText( vLabel, textFont, below, e, cx + xf.ox, numBottom - e * ( 0.32f + capT ), none, labelAlpha * ( 1.0f - msgAlpha ) );
		}
		if( msgAlpha > 0 && !msgText.empty() )
		{
			float e = fitEm( textFont, msgText, labelEm * 1.1f );
			float y = below.empty() ? numBottom - e * ( 0.32f + capT ) : belowY;
			LayoutText( vLabel, textFont, msgText, e, cx + xf.ox, y, none, msgAlpha * labelAlpha );
		}
	}

	// zero content
	bool drawLogo = false;
	float logoX0 = 0, logoY0 = 0, logoX1 = 0, logoY1 = 0;
	if( showZero && zeroAlpha > 0 )
	{
		float e      = Clamp01( (float)zt / 0.6f );
		float scale  = zeroFx == FX_TRANSFORM ? 0.25f + 0.75f * EaseOutBack( e ) : 0.85f + 0.15f * EaseOutBack( e );
		bool wantTxt = zeroShow == ZS_TEXT || zeroShow == ZS_BOTH || ( zeroShow == ZS_LOGO && !logoTex );
		bool wantLogo = ( zeroShow == ZS_LOGO || zeroShow == ZS_BOTH ) && logoTex && logoTexH > 0;
		std::string zText = Str( P_ZERO_TEXT );
		if( zText == "AGORA!" && CurrentScene().zeroText )
			zText = CurrentScene().zeroText;
		zText = ExpandYear( zText, year );
		Xform zx;
		zx.cx = cx, zx.cy = cy, zx.scale = scale;
		float textH = values[ P_SIZE ] * H * ( wantLogo ? 0.4f : 0.6f );
		float logoH = values[ P_SIZE ] * H * ( wantTxt ? 1.0f : 1.4f ) * values[ P_LOGO_SIZE ];
		logoH       = std::min( logoH, H * 0.95f );
		float textCy = cy, logoCy = cy;
		if( wantTxt && wantLogo )
		{
			float gapPx = textH * 0.25f;
			logoH       = std::max( 0.1f * H, std::min( logoH, 0.95f * H - gapPx - textH ) );// keep the text on screen
			float total = logoH + gapPx + textH;
			logoCy      = cy + total * 0.5f - logoH * 0.5f;
			textCy      = cy - total * 0.5f + textH * 0.5f;
		}
		if( wantTxt && !zText.empty() )
		{
			float capZ = std::max( 0.4f, zeroFont.digitTop );
			float ze   = textH / capZ;
			ze         = fitEm( zeroFont, zText, ze );
			if( zeroEmSmooth <= 0 )
				zeroEmSmooth = ze;
			zeroEmSmooth = ze;
			LayoutText( vZero, zeroFont, zText, ze, cx, textCy - capZ * ze * 0.5f, zx, zeroAlpha );
		}
		if( wantLogo )
		{
			float lw = logoH * logoTexW / (float)logoTexH;
			if( lw > W * 0.95f )
				lw = W * 0.95f, logoH = lw * logoTexH / (float)logoTexW;
			lw *= scale;
			float lh = logoH * scale;
			logoX0 = cx - lw * 0.5f, logoX1 = cx + lw * 0.5f;
			logoY0 = logoCy - lh * 0.5f, logoY1 = logoCy + lh * 0.5f;
			drawLogo = true;
			// image quad: local em == pixels, cell == image rect, uv in plane B slot
			Glyph img;
			img.empty = false;
			img.u0 = 0, img.v0 = 1, img.u1 = 1, img.v1 = 0;// image rows are top-down
			img.pl = 0, img.pb = 0, img.pr = 1, img.pt = 1;
			EmitQuad( vLogo, img, 0, img, 0, logoX0, logoY0, logoX1, logoY1, 0, 1, 0, 0, none, 1, TR_NONE, zeroAlpha, 0, false, 1 );
		}
	}

	// ---------------- render text layer ----------------
	glDisable( GL_DEPTH_TEST );
	glDisable( GL_CULL_FACE );
	glDisable( GL_SCISSOR_TEST );
	glBindFramebuffer( GL_FRAMEBUFFER, textRT.fbo );
	glViewport( 0, 0, textRT.w, textRT.h );
	glClearColor( 0, 0, 0, 0 );
	glClear( GL_COLOR_BUFFER_BIT );
	glEnable( GL_BLEND );
	glBlendFunc( GL_ONE, GL_ONE_MINUS_SRC_ALPHA );

	// Labels: metal styles are unreadable at small sizes -> flat accent colour; candy/flap -> flat main colour.
	const bool metal     = style == STYLE_GOLD || style == STYLE_CHROME;
	const int labelStyle = ( metal || style == STYLE_FLAP || style == STYLE_CANDY ) ? STYLE_SOLID : style;
	const int zeroStyle  = ( style == STYLE_FLAP || style == STYLE_CANDY ) ? STYLE_SOLID : style;
	DrawBatch( vNum, numberFont.Texture(), style, false );
	DrawBatch( vZero, zeroFont.Texture(), zeroStyle, false );
	if( labelStyle == STYLE_SOLID && style != STYLE_SOLID )
	{
		RGB lc = metal ? Mix( col.c, { 1, 1, 1 }, 0.25f ) : col.a;
		gColA = gColB = lc;
	}
	DrawBatch( vLabel, textFont.Texture(), labelStyle, false );
	if( drawLogo )
		DrawBatch( vLogo, logoTex, 0, true );
	glDisable( GL_BLEND );

	// ---------------- bloom ----------------
	glBindVertexArray( emptyVao );
	auto pass = [ & ]( RenderTarget& dst, GLuint prog, GLuint srcTex, float ux, float uy, const char* uname ) {
		glBindFramebuffer( GL_FRAMEBUFFER, dst.fbo );
		glViewport( 0, 0, dst.w, dst.h );
		glUseProgram( prog );
		glUniform1i( glGetUniformLocation( prog, "uSrc" ), 0 );
		glUniform2f( glGetUniformLocation( prog, uname ), ux, uy );
		glActiveTexture( GL_TEXTURE0 );
		glBindTexture( GL_TEXTURE_2D, srcTex );
		glDrawArrays( GL_TRIANGLES, 0, 3 );
	};
	pass( bloomA, progDown, textRT.tex, 1.0f / textRT.w, 1.0f / textRT.h, "uTexel" );
	pass( bloomB, progBlur, bloomA.tex, 1.0f / bloomA.w, 0, "uStep" );
	pass( bloomA, progBlur, bloomB.tex, 0, 1.0f / bloomA.h, "uStep" );
	pass( bloom2A, progDown, bloomA.tex, 1.0f / bloomA.w, 1.0f / bloomA.h, "uTexel" );
	pass( bloom2B, progBlur, bloom2A.tex, 1.0f / bloom2A.w, 0, "uStep" );
	pass( bloom2A, progBlur, bloom2B.tex, 0, 1.0f / bloom2A.h, "uStep" );

	// ---------------- composite into the host ----------------
	glBindFramebuffer( GL_FRAMEBUFFER, hostFBO );
	glViewport( currentViewport.x, currentViewport.y, W, H );
	glUseProgram( progComp );
	auto u1f = [ & ]( const char* n, float x ) { glUniform1f( glGetUniformLocation( progComp, n ), x ); };
	auto u1i = [ & ]( const char* n, int x ) { glUniform1i( glGetUniformLocation( progComp, n ), x ); };
	auto u3f = [ & ]( const char* n, RGB c ) { glUniform3f( glGetUniformLocation( progComp, n ), c.r, c.g, c.b ); };
	bgTime += dt * values[ P_BG_SPEED ];
	const Scene& sc = CurrentScene();
	u1i( "uText", 0 );
	u1i( "uBloom", 1 );
	u1i( "uBloom2", 2 );
	glUniform2f( glGetUniformLocation( progComp, "uRes" ), (float)W, (float)H );
	glUniform2f( glGetUniformLocation( progComp, "uCenter" ), cx / W, cy / H );
	u1f( "uTime", (float)std::fmod( bgTime, 3600.0 ) );
	u1f( "uClock", (float)std::fmod( now, 3600.0 ) );
	u1i( "uBg", CurrentBackground() );
	u3f( "uColA", col.a );
	u3f( "uColB", col.b );
	u3f( "uColC", col.c );
	u3f( "uColD", col.d );
	u3f( "uSolid", Hsv( values[ P_BG_HUE ], values[ P_BG_SAT ], values[ P_BG_BRI ] ) );
	u1f( "uBgDim", values[ P_BG_BRIGHTNESS ] );
	u1f( "uGlow", values[ P_GLOW ] * sc.glow * ( style == STYLE_NEON ? 1.0f : 1.0f ) );
	u1f( "uTension", tension );
	u1f( "uPulse", pulse );
	u1f( "uEdgePulse", edgePulse );
	u1f( "uFade", fade );
	u1f( "uLedPx", std::max( 3.0f, em * 0.045f ) );
	u1i( "uLed", style == STYLE_LED ? 1 : 0 );
	u1i( "uZeroFx", zeroFx );
	{
		bool showProg = progMode != PROG_NONE && !showZero && fade > 0 && numbersAlpha > 0.01f;
		u1i( "uProg", showProg ? progMode : 0 );
		u1f( "uProgress", progress );
		u1f( "uProgAlpha", numbersAlpha );
		glUniform2f( glGetUniformLocation( progComp, "uProgC" ), cx, cy );
		u1f( "uProgR", ringR );
		u1f( "uProgT", std::max( 3.0f, ringR * 0.045f ) );
		float barW = std::clamp( widthEm * em * 1.05f, 0.3f * W, 0.85f * W );
		float barH = std::max( 4.0f, blockEm * em * 0.06f );
		float barY = numBottom - blockEm * em * 0.16f - barH * 0.5f;
		if( !ExpandYear( Str( P_LABEL_BELOW ), year ).empty() || msgAlpha > 0 )
			barY -= labelEm * 1.45f;
		glUniform4f( glGetUniformLocation( progComp, "uBar" ), cx, std::max( barY, barH * 2.0f ), barW, barH );
	}
	u1f( "uZeroT", (float)( zt >= 0 && zt < 30 ? zt : -1.0 ) );
	glActiveTexture( GL_TEXTURE0 );
	glBindTexture( GL_TEXTURE_2D, textRT.tex );
	glActiveTexture( GL_TEXTURE1 );
	glBindTexture( GL_TEXTURE_2D, bloomA.tex );
	glActiveTexture( GL_TEXTURE2 );
	glBindTexture( GL_TEXTURE_2D, bloom2A.tex );
	glDrawArrays( GL_TRIANGLES, 0, 3 );

	// restore default state
	glActiveTexture( GL_TEXTURE2 );
	glBindTexture( GL_TEXTURE_2D, 0 );
	glActiveTexture( GL_TEXTURE1 );
	glBindTexture( GL_TEXTURE_2D, 0 );
	glActiveTexture( GL_TEXTURE0 );
	glBindTexture( GL_TEXTURE_2D, 0 );
	glBindVertexArray( 0 );
	glUseProgram( 0 );
	return FF_SUCCESS;
}
