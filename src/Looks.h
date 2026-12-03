#pragma once
// Scenes, palettes, number styles, transitions and backgrounds.
#include <vector>
#include <string>

namespace cda
{
struct RGB
{
	float r, g, b;
};

enum Style
{
	STYLE_SOLID = 0,
	STYLE_NEON,
	STYLE_CHROME,
	STYLE_OUTLINE,
	STYLE_GOLD,
	STYLE_GLASS,
	STYLE_FLAP,
	STYLE_LED,
	STYLE_GRADIENT,
	STYLE_CANDY,
	STYLE_COUNT
};
static const char* kStyleNames[ STYLE_COUNT ] = { "Solid", "Neon tube", "Liquid metal", "Outline", "Gold", "Glass", "Split-flap", "LED dots", "Gradient", "Candy cane" };

enum Transition
{
	TR_NONE = 0,
	TR_FADE,
	TR_ROLL,
	TR_FLIP,
	TR_FLICKER,
	TR_MELT,
	TR_PARTICLES,
	TR_ZOOM,
	TR_COUNT
};
static const char* kTransitionNames[ TR_COUNT ] = { "Cut", "Fade", "Roll", "Split-flap flip", "Neon flicker", "Metal flow", "Particles", "Zoom" };
static const float kTransitionTime[ TR_COUNT ]  = { 0.0f, 0.35f, 0.45f, 0.55f, 0.6f, 0.75f, 0.7f, 0.45f };

enum Background
{
	BG_SOLID = 0,
	BG_BRICK,
	BG_BOARD,
	BG_STARS,
	BG_SYNTHWAVE,
	BG_AURORA,
	BG_RAYS,
	BG_BOKEH,
	BG_PLASMA,
	BG_TUNNEL,
	BG_WAVES,
	BG_LED,
	BG_SOFT,
	BG_SNOW,
	BG_FIREWORKS,
	BG_LIGHTS,
	BG_CHAMPAGNE,
	BG_DISCO,
	BG_KEYNOTE,
	BG_CIRCUIT,
	BG_MESH,
	BG_GEO,
	BG_LIGHT,
	BG_COUNT
};
static const char* kBackgroundNames[ BG_COUNT ] = { "Solid", "Brick wall", "Flap board", "Stars", "Synthwave", "Aurora", "Light rays",
	                                                "Bokeh", "Plasma", "Tunnel", "Liquid waves", "LED panel", "Soft gradient" , "Snowy night", "Fireworks", "Christmas lights", "Champagne", "Disco", "Keynote", "Circuit", "Gradient mesh", "Geometric", "Clean light"};

/// A palette: A = main number colour, B = second colour (gradients), C = accent/glow, D = background tint.
struct Palette
{
	const char* name;
	RGB a, b, c, d;
};

static const Palette kPalettes[] = {
	{ "Neon Cyan", { 0.35f, 0.95f, 1.0f }, { 0.1f, 0.55f, 1.0f }, { 0.0f, 0.8f, 1.0f }, { 0.03f, 0.05f, 0.09f } },
	{ "Hot Pink", { 1.0f, 0.35f, 0.8f }, { 0.75f, 0.2f, 1.0f }, { 1.0f, 0.15f, 0.65f }, { 0.08f, 0.02f, 0.07f } },
	{ "Airport", { 0.98f, 0.96f, 0.88f }, { 1.0f, 0.82f, 0.25f }, { 1.0f, 0.75f, 0.15f }, { 0.05f, 0.05f, 0.06f } },
	{ "Chrome", { 0.85f, 0.9f, 1.0f }, { 0.45f, 0.55f, 0.75f }, { 0.6f, 0.8f, 1.0f }, { 0.04f, 0.05f, 0.08f } },
	{ "Ice", { 0.8f, 0.95f, 1.0f }, { 0.4f, 0.7f, 1.0f }, { 0.5f, 0.85f, 1.0f }, { 0.01f, 0.03f, 0.07f } },
	{ "Pure White", { 1.0f, 1.0f, 1.0f }, { 0.75f, 0.78f, 0.82f }, { 0.9f, 0.92f, 1.0f }, { 0.06f, 0.06f, 0.07f } },
	{ "Synth Sunset", { 1.0f, 0.85f, 0.3f }, { 1.0f, 0.2f, 0.6f }, { 0.3f, 0.8f, 1.0f }, { 0.08f, 0.02f, 0.12f } },
	{ "Cinema Amber", { 1.0f, 0.82f, 0.55f }, { 0.95f, 0.55f, 0.2f }, { 1.0f, 0.65f, 0.3f }, { 0.05f, 0.03f, 0.02f } },
	{ "Aurora", { 0.6f, 1.0f, 0.8f }, { 0.4f, 0.5f, 1.0f }, { 0.3f, 1.0f, 0.7f }, { 0.01f, 0.03f, 0.06f } },
	{ "LED Red", { 1.0f, 0.18f, 0.12f }, { 1.0f, 0.4f, 0.1f }, { 1.0f, 0.1f, 0.05f }, { 0.03f, 0.01f, 0.01f } },
	{ "Gold", { 1.0f, 0.86f, 0.5f }, { 0.75f, 0.5f, 0.15f }, { 1.0f, 0.78f, 0.35f }, { 0.05f, 0.03f, 0.01f } },
	{ "Rainbow", { 1.0f, 0.3f, 0.4f }, { 0.3f, 0.6f, 1.0f }, { 1.0f, 0.9f, 0.2f }, { 0.04f, 0.02f, 0.08f } },
	{ "Emerald", { 0.45f, 1.0f, 0.55f }, { 0.1f, 0.7f, 0.45f }, { 0.2f, 1.0f, 0.5f }, { 0.01f, 0.05f, 0.03f } },
	{ "Violet", { 0.75f, 0.55f, 1.0f }, { 0.45f, 0.25f, 1.0f }, { 0.65f, 0.35f, 1.0f }, { 0.04f, 0.02f, 0.08f } },
	{ "Fire", { 1.0f, 0.75f, 0.2f }, { 1.0f, 0.25f, 0.05f }, { 1.0f, 0.45f, 0.1f }, { 0.07f, 0.02f, 0.0f } },
	{ "Ocean", { 0.4f, 0.85f, 1.0f }, { 0.1f, 0.35f, 0.9f }, { 0.15f, 0.6f, 1.0f }, { 0.0f, 0.03f, 0.07f } },
	{ "Mint", { 0.7f, 1.0f, 0.9f }, { 0.3f, 0.9f, 0.8f }, { 0.4f, 1.0f, 0.85f }, { 0.02f, 0.05f, 0.05f } },
	{ "Ruby", { 1.0f, 0.3f, 0.35f }, { 0.7f, 0.05f, 0.2f }, { 1.0f, 0.15f, 0.25f }, { 0.06f, 0.0f, 0.02f } },
	{ "Christmas", { 0.95f, 0.15f, 0.15f }, { 0.1f, 0.6f, 0.25f }, { 1.0f, 0.8f, 0.35f }, { 0.02f, 0.06f, 0.04f } },
	{ "Snow", { 0.92f, 0.97f, 1.0f }, { 0.55f, 0.75f, 1.0f }, { 0.7f, 0.88f, 1.0f }, { 0.02f, 0.04f, 0.1f } },
	{ "New Year Gold", { 1.0f, 0.88f, 0.55f }, { 0.85f, 0.88f, 0.95f }, { 1.0f, 0.75f, 0.3f }, { 0.01f, 0.02f, 0.07f } },
	{ "Champagne", { 1.0f, 0.92f, 0.72f }, { 0.8f, 0.6f, 0.3f }, { 1.0f, 0.85f, 0.55f }, { 0.08f, 0.05f, 0.02f } },
	{ "Disco", { 1.0f, 0.45f, 0.95f }, { 0.35f, 0.9f, 1.0f }, { 1.0f, 0.85f, 0.2f }, { 0.03f, 0.01f, 0.06f } },
	{ "Corporate Blue", { 0.97f, 0.98f, 1.0f }, { 0.55f, 0.72f, 1.0f }, { 0.04f, 0.52f, 1.0f }, { 0.02f, 0.05f, 0.12f } },
	{ "Brand Purple", { 1.0f, 1.0f, 1.0f }, { 0.78f, 0.72f, 1.0f }, { 0.49f, 0.3f, 1.0f }, { 0.07f, 0.04f, 0.18f } },
	{ "Daylight", { 0.06f, 0.12f, 0.26f }, { 0.12f, 0.33f, 0.75f }, { 0.0f, 0.45f, 1.0f }, { 0.93f, 0.95f, 0.97f } },
	{ "Teal", { 0.96f, 1.0f, 1.0f }, { 0.37f, 0.92f, 0.83f }, { 0.08f, 0.72f, 0.65f }, { 0.015f, 0.07f, 0.09f } },
	{ "Graphite", { 0.96f, 0.96f, 0.96f }, { 0.6f, 0.62f, 0.66f }, { 1.0f, 0.48f, 0.1f }, { 0.07f, 0.08f, 0.09f } },
};
static const int kPaletteCount = (int)( sizeof( kPalettes ) / sizeof( kPalettes[ 0 ] ) );

/// Fonts tried in order (Windows names first, then macOS, then Linux); the built-in font is the last resort.
struct Scene
{
	const char* name;
	int background;
	int style;
	int transition;
	int palette;// index into kPalettes
	float glow; // bloom strength
	std::vector< std::string > numberFonts;
	std::vector< std::string > textFonts;
	int zeroFx           = 1;      // used when "Zero Effect" is "Scene" (1 = light burst)
	const char* zeroText = nullptr;// used when "Zero Text" is left at the default "AGORA!"
	int progress         = 0;      // 0 none, 1 ring, 2 bar (used when "Progress" is "Scene")
};

enum ProgressMode
{
	PROG_NONE = 0,
	PROG_RING,
	PROG_BAR
};

// Zero effects (values of the "Zero Effect" parameter)
enum ZeroFx
{
	FX_NONE = 0,
	FX_BURST,
	FX_FLASH,
	FX_TRANSFORM,
	FX_CONFETTI,
	FX_FIREWORKS,
	FX_SCENE,// "Scene": the scene's own effect
	FX_COUNT
};

static const std::vector< std::string > kTextDefault = { "Segoe UI Semibold", "Segoe UI", "Helvetica Neue Medium", "Helvetica Neue", "Avenir Next", "Arial", "DejaVu Sans" };

static const Scene kScenes[] = {
	{ "Neon", BG_BRICK, STYLE_NEON, TR_FLICKER, 0, 1.4f,
	  { "Arial Rounded MT Bold", "Segoe UI Semibold", "Arial Rounded MT", "Helvetica Neue", "Arial", "DejaVu Sans" },
	  { "Arial Rounded MT Bold", "Segoe UI Semibold", "Helvetica Neue", "Arial" } },
	{ "Pink neon", BG_BRICK, STYLE_NEON, TR_FLICKER, 1, 1.5f,
	  { "Segoe UI Semibold", "Arial Rounded MT Bold", "Helvetica Neue", "Arial", "DejaVu Sans" },
	  { "Segoe UI Semibold", "Helvetica Neue", "Arial" } },
	{ "Split-flap", BG_BOARD, STYLE_FLAP, TR_FLIP, 2, 0.25f,
	  { "Bahnschrift SemiBold Condensed", "Bahnschrift", "DIN Condensed Bold", "DIN Condensed", "Helvetica Neue Condensed Bold", "Arial Narrow Bold", "Roboto Condensed", "DejaVu Sans Condensed Bold" },
	  { "Bahnschrift", "DIN Alternate Bold", "Helvetica Neue", "Arial" } },
	{ "Liquid metal", BG_WAVES, STYLE_CHROME, TR_MELT, 3, 0.6f,
	  { "Impact", "Arial Black", "Helvetica Neue Condensed Black", "Futura Condensed ExtraBold", "DejaVu Sans Bold" },
	  { "Segoe UI Semibold", "Helvetica Neue Medium", "Arial" } },
	{ "Particles", BG_STARS, STYLE_SOLID, TR_PARTICLES, 4, 1.0f,
	  { "Segoe UI Semilight", "Segoe UI Light", "Helvetica Neue Light", "Avenir Next", "Arial", "DejaVu Sans" },
	  { "Segoe UI Light", "Helvetica Neue Light", "Arial" } },
	{ "Minimal", BG_SOFT, STYLE_SOLID, TR_FADE, 5, 0.15f,
	  { "Segoe UI Light", "Helvetica Neue UltraLight", "Helvetica Neue Light", "Avenir Next Ultra Light", "Arial", "DejaVu Sans" },
	  { "Segoe UI Light", "Helvetica Neue Light", "Arial" } },
	{ "Synthwave", BG_SYNTHWAVE, STYLE_GRADIENT, TR_ROLL, 6, 1.0f,
	  { "Arial Black", "Futura Bold", "Futura", "Impact", "DejaVu Sans Bold" },
	  { "Segoe UI Semibold", "Futura", "Arial" } },
	{ "Cinema", BG_RAYS, STYLE_SOLID, TR_ZOOM, 7, 0.8f,
	  { "Bahnschrift", "Futura Medium", "Futura", "Century Gothic", "Avenir Next", "Arial" },
	  { "Bahnschrift", "Futura", "Century Gothic", "Arial" } },
	{ "Aurora", BG_AURORA, STYLE_GLASS, TR_FADE, 8, 0.9f,
	  { "Segoe UI Semibold", "Avenir Next Demi Bold", "Helvetica Neue Medium", "Arial", "DejaVu Sans" },
	  { "Segoe UI", "Avenir Next", "Helvetica Neue", "Arial" } },
	{ "LED board", BG_LED, STYLE_LED, TR_NONE, 9, 0.9f,
	  { "Consolas Bold", "Consolas", "Menlo Bold", "Menlo", "Courier New Bold", "DejaVu Sans Mono Bold" },
	  { "Consolas Bold", "Menlo Bold", "Courier New Bold", "DejaVu Sans Mono Bold" } },
	{ "Gold gala", BG_BOKEH, STYLE_GOLD, TR_ZOOM, 10, 0.7f,
	  { "Didot", "Bodoni 72", "Bodoni MT", "Times New Roman Bold", "Georgia Bold", "DejaVu Serif Bold" },
	  { "Didot", "Bodoni MT", "Times New Roman", "Georgia" } },
	{ "Party", BG_PLASMA, STYLE_OUTLINE, TR_ROLL, 11, 1.2f,
	  { "Arial Black", "Impact", "Helvetica Neue Condensed Black", "DejaVu Sans Bold" },
	  { "Arial Black", "Helvetica Neue Bold", "Arial" } },
	// --- holidays ---
	{ "Christmas", BG_LIGHTS, STYLE_GOLD, TR_ZOOM, 18, 0.9f,
	  { "Cooper Black", "Georgia Bold", "Bodoni 72 Bold", "Times New Roman Bold", "DejaVu Serif Bold" },
	  { "Georgia", "Baskerville", "Times New Roman", "DejaVu Serif" }, FX_CONFETTI, "FELIZ NATAL!" },
	{ "Candy cane", BG_SNOW, STYLE_CANDY, TR_ROLL, 18, 0.5f,
	  { "Arial Rounded MT Bold", "Cooper Black", "Arial Black", "DejaVu Sans Bold" },
	  { "Arial Rounded MT Bold", "Segoe UI Semibold", "Helvetica Neue", "Arial" }, FX_CONFETTI, "FELIZ NATAL!" },
	{ "Snowy night", BG_SNOW, STYLE_GLASS, TR_FADE, 19, 0.9f,
	  { "Segoe UI Semibold", "Avenir Next Demi Bold", "Helvetica Neue Medium", "Arial", "DejaVu Sans" },
	  { "Segoe UI", "Avenir Next", "Helvetica Neue", "Arial" }, FX_FLASH, "FELIZ NATAL!" },
	{ "New Year", BG_FIREWORKS, STYLE_GOLD, TR_FLIP, 20, 0.8f,
	  { "Bahnschrift SemiBold", "Bahnschrift", "Futura Bold", "Futura", "Century Gothic", "DejaVu Sans Bold" },
	  { "Bahnschrift", "Futura", "Century Gothic", "Arial" }, FX_FIREWORKS, "FELIZ {ano}!" },
	{ "Champagne", BG_CHAMPAGNE, STYLE_GRADIENT, TR_PARTICLES, 21, 0.7f,
	  { "Didot", "Bodoni 72", "Bodoni MT", "Times New Roman Bold", "DejaVu Serif Bold" },
	  { "Didot", "Bodoni MT", "Times New Roman", "DejaVu Serif" }, FX_FIREWORKS, "FELIZ ANO NOVO!" },
	{ "Disco", BG_DISCO, STYLE_NEON, TR_ROLL, 22, 1.4f,
	  { "Arial Black", "Futura Bold", "Impact", "DejaVu Sans Bold" },
	  { "Arial Black", "Futura", "Arial" }, FX_CONFETTI, nullptr },
	// --- corporate ---
	{ "Keynote", BG_KEYNOTE, STYLE_SOLID, TR_FADE, 23, 0.25f,
	  { "Segoe UI Light", "SF Pro Display Light", "Helvetica Neue Light", "Avenir Next", "Arial", "DejaVu Sans" },
	  { "Segoe UI", "SF Pro Display", "Helvetica Neue", "Arial" }, FX_FLASH, "BEM-VINDOS", PROG_NONE },
	{ "Progress ring", BG_KEYNOTE, STYLE_SOLID, TR_ROLL, 23, 0.35f,
	  { "Segoe UI Semibold", "SF Pro Display Semibold", "Helvetica Neue Medium", "Avenir Next Demi Bold", "Arial", "DejaVu Sans" },
	  { "Segoe UI", "SF Pro Display", "Helvetica Neue", "Arial" }, FX_TRANSFORM, nullptr, PROG_RING },
	{ "Tech launch", BG_CIRCUIT, STYLE_SOLID, TR_ZOOM, 26, 0.9f,
	  { "Bahnschrift SemiBold", "Bahnschrift", "DIN Alternate Bold", "Eurostile", "Helvetica Neue Medium", "DejaVu Sans Bold" },
	  { "Bahnschrift", "DIN Alternate", "Helvetica Neue", "Arial" }, FX_BURST, nullptr, PROG_BAR },
	{ "Gradient flow", BG_MESH, STYLE_SOLID, TR_ROLL, 24, 0.3f,
	  { "Segoe UI Semibold", "Avenir Next Demi Bold", "Helvetica Neue Medium", "Arial", "DejaVu Sans Bold" },
	  { "Segoe UI", "Avenir Next", "Helvetica Neue", "Arial" }, FX_CONFETTI, nullptr, PROG_NONE },
	{ "Clean light", BG_LIGHT, STYLE_SOLID, TR_FADE, 25, 0.0f,
	  { "Segoe UI Semibold", "SF Pro Display Semibold", "Helvetica Neue Medium", "Avenir Next Demi Bold", "Arial", "DejaVu Sans Bold" },
	  { "Segoe UI", "SF Pro Display", "Helvetica Neue", "Arial" }, FX_TRANSFORM, "BEM-VINDOS", PROG_BAR },
	{ "Geometric", BG_GEO, STYLE_SOLID, TR_FLIP, 27, 0.4f,
	  { "Bahnschrift", "Futura Medium", "Futura", "Century Gothic", "Avenir Next", "Arial" },
	  { "Bahnschrift", "Futura", "Century Gothic", "Arial" }, FX_TRANSFORM, nullptr, PROG_NONE },
};
static const int kSceneCount = (int)( sizeof( kScenes ) / sizeof( kScenes[ 0 ] ) );

}// namespace cda
