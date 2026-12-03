#pragma once
#include <FFGLSDK.h>
#include <atomic>
#include <mutex>
#include <string>
#include <vector>

#include "FontAtlas.h"
#include "GLUtil.h"
#include "Looks.h"
#include "Timer.h"

enum Param : unsigned int
{
	// Control (all MIDI/OSC mappable in Resolume)
	P_START_PAUSE = 0,
	P_RESTART,
	P_PLUS_MIN,
	P_MINUS_MIN,
	P_REHEARSE,
	P_SURPRISE,
	P_AUTO_START,
	P_RESTART_ON_SHOW,
	// Time
	P_MODE,
	P_HOURS,
	P_MINUTES,
	P_SECONDS,
	P_TARGET,
	P_FORMAT,
	P_LEADING_ZERO,
	P_AFTER_ZERO,
	P_ZERO_ON_BEAT,
	// Look
	P_SCENE,
	P_PALETTE,
	P_CUSTOM_HUE,
	P_CUSTOM_SAT,
	P_CUSTOM_BRI,
	P_STYLE,
	P_TRANSITION,
	P_BACKGROUND,
	P_BG_HUE,
	P_BG_SAT,
	P_BG_BRI,
	P_BG_BRIGHTNESS,
	P_BG_SPEED,
	P_SIZE,
	P_POS_X,
	P_POS_Y,
	P_GLOW,
	// Text
	P_NUMBER_FONT,
	P_TEXT_FONT,
	P_ZERO_FONT,
	P_LABEL_ABOVE,
	P_LABEL_BELOW,
	P_LABEL_SIZE,
	// Drama
	P_TENSION,
	P_TENSION_START,
	P_LAST10,
	P_SHAKE,
	// At zero
	P_ZERO_FX,
	P_ZERO_SHOW,
	P_ZERO_TEXT,
	P_LOGO,
	P_ZERO_HOLD,
	// Messages
	P_MSG1,
	P_MSG1_AT,
	P_MSG2,
	P_MSG2_AT,
	P_MSG3,
	P_MSG3_AT,
	P_MSG_DURATION,
	// added in 1.2 (appended so saved compositions keep their parameter order)
	P_PROGRESS,
	// added in 1.3
	P_START_ON_TRIGGER,
	P_LOGO_SIZE,
	P_COUNT
};

class CountdownArena : public CFFGLPlugin
{
public:
	CountdownArena();
	~CountdownArena() override;

	FFResult InitGL( const FFGLViewportStruct* vp ) override;
	FFResult ProcessOpenGL( ProcessOpenGLStruct* pGL ) override;
	FFResult DeInitGL() override;

	FFResult SetFloatParameter( unsigned int index, float value ) override;
	float GetFloatParameter( unsigned int index ) override;
	FFResult SetTextParameter( unsigned int index, const char* value ) override;
	char* GetTextParameter( unsigned int index ) override;
	char* GetParameterDisplay( unsigned int index ) override;

private:
	struct CellState
	{
		uint32_t cur = 0, prev = 0;
		double changed = -1e9;
	};
	struct Xform
	{
		float cx = 0, cy = 0, scale = 1, ox = 0, oy = 0;
	};
	struct Colors
	{
		cda::RGB a, b, c, d;
	};

	void HandleEvents( double now );
	void UpdateFonts();
	void UpdateLogo();
	int SceneIndex() const;
	const cda::Scene& CurrentScene() const;
	int CurrentStyle() const;
	int CurrentTransition() const;
	int CurrentBackground() const;// -1 transparent
	Colors CurrentColors() const;
	double DurationSeconds() const;
	std::string Str( unsigned int index );

	void UpdateCells( const std::string& text, double now );
	float LayoutNumbers( std::vector< float >& v, cda::FontAtlas& f, float emPx, float originX, float baseline, const Xform& xf,
	                     float alpha, int transition, float transDur, bool cards, double now, bool dryRun, float* outWidthEm );
	float LayoutText( std::vector< float >& v, cda::FontAtlas& f, const std::string& text, float emPx, float cx, float baseline,
	                  const Xform& xf, float alpha );
	void EmitQuad( std::vector< float >& v, const cda::Glyph& ga, float gax, const cda::Glyph& gb, float gbx, float cx0, float cy0,
	               float cx1, float cy1, float margin, float emPx, float originX, float baseline, const Xform& xf, float t,
	               int transition, float alpha, float seed, bool card, float bright );
	void DrawBatch( const std::vector< float >& v, GLuint texture, int style, bool image );

	// parameters
	float values[ P_COUNT ] = {};
	std::string texts[ P_COUNT ];
	std::mutex paramMutex;
	std::atomic< int > pendingStartPause{ 0 }, pendingRestart{ 0 }, pendingPlus{ 0 }, pendingMinus{ 0 }, pendingRehearse{ 0 },
		pendingSurprise{ 0 };
	std::string displayBuf;

	// timing
	cda::Timer timer;
	cda::Timer rehearsal;
	bool rehearsing       = false;
	double lastFrame      = -1;
	double lastFrameReal  = -1;
	bool firstFrame       = true;
	double msgStart[ 3 ]  = { -1e9, -1e9, -1e9 };
	int msgActive         = -1;
	float tensionSmooth   = 0;
	float emSmooth        = 0;
	float zeroEmSmooth    = 0;
	double bgTime         = 0;
	unsigned int rng      = 12345;

	// fonts & logo
	cda::FontAtlas numberFont, textFont, zeroFont;
	std::string numberFontKey = "\x01", textFontKey = "\x01", zeroFontKey = "\x01";
	std::vector< unsigned char > logoPixels;
	int logoW = 0, logoH = 0;
	bool logoDirty = false;
	std::string logoPath;
	GLuint logoTex = 0;
	int logoTexW = 0, logoTexH = 0;

	// transitions
	std::vector< CellState > cells;
	std::string shownNumbers;

	// GL
	GLuint progText = 0, progDown = 0, progBlur = 0, progComp = 0;
	GLuint vao = 0, vbo = 0, emptyVao = 0;
	cda::RenderTarget textRT, bloomA, bloomB, bloom2A, bloom2B;
};
