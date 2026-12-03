#pragma once
// GLSL 4.10 core shaders.

namespace cda
{
// ---------------------------------------------------------------------------
// Fullscreen triangle (no vertex buffers)
// ---------------------------------------------------------------------------
static const char kFullscreenVS[] = R"(#version 410 core
out vec2 vUV;
void main()
{
	vec2 p = vec2( float( ( gl_VertexID << 1 ) & 2 ), float( gl_VertexID & 2 ) );
	vUV = p;
	gl_Position = vec4( p * 2.0 - 1.0, 0.0, 1.0 );
}
)";

// ---------------------------------------------------------------------------
// Text: one quad per character cell, with the previous and the next glyph so the
// fragment shader can run the digit transitions.
// ---------------------------------------------------------------------------
static const char kTextVS[] = R"(#version 410 core
layout( location = 0 ) in vec4 aPosLocal;// xy: pixels, zw: cell-local em
layout( location = 1 ) in vec4 aCell;    // cell box in em (x0, y0, x1, y1)
layout( location = 2 ) in vec4 aPlaneA;  // previous glyph: plane bounds (em)
layout( location = 3 ) in vec4 aUvA;     //                 atlas rect
layout( location = 4 ) in vec4 aPlaneB;  // current glyph
layout( location = 5 ) in vec4 aUvB;
layout( location = 6 ) in vec4 aMisc;    // progress, transition, alpha, seed
layout( location = 7 ) in vec4 aMisc2;   // card, brightness, 0, 0
uniform vec2 uViewport;
out vec2 vLocal;
flat out vec4 vCell, vPlaneA, vUvA, vPlaneB, vUvB, vMisc, vMisc2;
void main()
{
	gl_Position = vec4( aPosLocal.xy / uViewport * 2.0 - 1.0, 0.0, 1.0 );
	vLocal = aPosLocal.zw;
	vCell = aCell; vPlaneA = aPlaneA; vUvA = aUvA; vPlaneB = aPlaneB; vUvB = aUvB; vMisc = aMisc; vMisc2 = aMisc2;
}
)";

static const char kTextFS[] = R"(#version 410 core
uniform sampler2D uAtlas;
uniform int uStyle;
uniform int uImage;      // 1: the quad is an RGBA image (logo), uv in vUvB
uniform vec3 uColA, uColB, uColC;
uniform float uTime;
uniform float uSpreadEm;
in vec2 vLocal;
flat in vec4 vCell, vPlaneA, vUvA, vPlaneB, vUvB, vMisc, vMisc2;
out vec4 fragColor;

const float PI = 3.14159265;
float hash( vec2 p ) { return fract( sin( dot( p, vec2( 127.1, 311.7 ) ) ) * 43758.5453 ); }
float noise( vec2 p )
{
	vec2 i = floor( p ), f = fract( p );
	f = f * f * ( 3.0 - 2.0 * f );
	return mix( mix( hash( i ), hash( i + vec2( 1, 0 ) ), f.x ), mix( hash( i + vec2( 0, 1 ) ), hash( i + vec2( 1, 1 ) ), f.x ), f.y );
}

vec2 cellMin, cellSize;
float emPerPx;

float sdfAt( vec4 plane, vec4 uvr, vec2 p )
{
	vec2 sz = plane.zw - plane.xy;
	if( sz.x <= 0.0 || sz.y <= 0.0 ) return 0.0;
	vec2 q = ( p - plane.xy ) / sz;
	if( q.x < 0.0 || q.y < 0.0 || q.x > 1.0 || q.y > 1.0 ) return 0.0;
	return texture( uAtlas, mix( uvr.xy, uvr.zw, q ) ).r;
}

// Premultiplied colour of the number style for an SDF value s at normalised cell position n.
vec4 shade( float s, vec2 n )
{
	float d  = ( s - 0.5 ) * 2.0 * uSpreadEm;// em, > 0 inside
	float aw = max( emPerPx * 0.75, 1e-4 );
	float fill = smoothstep( -aw, aw, d );
	vec3 c = uColA;
	float a = fill;
	if( uStyle == 0 )// solid
	{
		c = mix( uColB, uColA, smoothstep( -0.1, 0.9, n.y ) );
		c = mix( c, uColA, 0.5 );
	}
	else if( uStyle == 1 )// neon tube: bright core along the stroke, faint fill
	{
		float th   = 0.04;
		float tube = 1.0 - smoothstep( th - aw, th + aw, abs( d - th ) );
		float core = 1.0 - smoothstep( 0.0, th * 0.9, abs( d - th ) );
		c = mix( uColA, vec3( 1.0 ), core * core * 0.8 );
		a = max( tube, fill * 0.12 );
		c = mix( uColA * 0.5, c, tube );
	}
	else if( uStyle == 2 || uStyle == 4 )// liquid metal / gold
	{
		float y = n.y + 0.05 * sin( n.x * 5.0 + uTime * 1.3 );
		vec3 hi = uStyle == 2 ? vec3( 1.0 ) : vec3( 1.0, 0.96, 0.8 );
		vec3 lo = uStyle == 2 ? uColB * 0.25 : uColB * 0.45;
		vec3 top = mix( uColA * 0.75, hi, smoothstep( 0.5, 1.05, y ) );
		vec3 bot = mix( lo, uColA, smoothstep( 0.0, 0.48, y ) );
		c = y > 0.5 ? top : bot;
		float bevel = smoothstep( 0.05, 0.0, d ) * step( 0.0, d );
		c = mix( c, hi, bevel * 0.55 );
		float sx = n.x * 0.8 + n.y * 0.5 - ( fract( uTime * 0.18 ) * 3.6 - 1.2 );
		c += hi * exp( -sx * sx * 40.0 ) * 0.7;
		if( uStyle == 4 )
		{
			vec2 g = floor( n * 18.0 );
			float tw = hash( g + floor( uTime * 2.0 ) );
			float sp = step( 0.985, tw ) * ( 1.0 - length( fract( n * 18.0 ) - 0.5 ) * 2.5 );
			c += vec3( 1.0, 0.95, 0.8 ) * max( sp, 0.0 ) * 1.5;
		}
	}
	else if( uStyle == 3 )// outline
	{
		float th = 0.028;
		float band = 1.0 - smoothstep( th - aw, th + aw, abs( d ) );
		c = mix( uColA, uColC, n.x );
		a = max( band, fill * 0.08 );
	}
	else if( uStyle == 5 )// glass
	{
		float rim = 1.0 - smoothstep( 0.0, 0.05, abs( d - 0.02 ) );
		float hl  = smoothstep( 0.55, 0.75, n.y ) * 0.35;
		c = mix( uColA, vec3( 1.0 ), max( rim * 0.7, hl ) );
		a = fill * 0.35 + rim * fill * 0.65;
		a = max( a, rim * 0.6 );
	}
	else if( uStyle == 6 || uStyle == 7 )// split-flap / LED: flat colour
	{
		c = uColA;
	}
	else if( uStyle == 8 )// gradient (synthwave chrome)
	{
		float y = n.y;
		vec3 top = mix( uColA, vec3( 1.0 ), smoothstep( 0.55, 1.0, y ) * 0.6 );
		vec3 bot = mix( uColB, uColA, smoothstep( 0.0, 0.5, y ) );
		c = y > 0.5 ? top : bot;
		float edge = 1.0 - smoothstep( 0.0, 0.03, abs( d - 0.012 ) );
		c = mix( c, uColC, edge * 0.8 );
	}
	else if( uStyle == 9 )// candy cane: diagonal stripes with a glossy highlight
	{
		float st = smoothstep( 0.46, 0.54, fract( ( n.x * 0.55 + n.y ) * 3.0 - uTime * 0.12 ) );
		c = mix( uColA, vec3( 1.0, 0.97, 0.94 ), st );
		float rim = smoothstep( 0.04, 0.0, d ) * step( 0.0, d );
		c = mix( c, uColA * 0.45, rim * 0.6 );
		c += vec3( 1.0 ) * exp( -pow( ( n.y - 0.8 ) * 7.0, 2.0 ) ) * 0.22 * smoothstep( 0.0, 0.05, d );
	}
	return vec4( c * a, a );
}

vec4 glyphA( vec2 n ) { vec2 p = cellMin + n * cellSize; return shade( sdfAt( vPlaneA, vUvA, p ), n ); }
vec4 glyphB( vec2 n ) { vec2 p = cellMin + n * cellSize; return shade( sdfAt( vPlaneB, vUvB, p ), n ); }

// Split-flap card with the glyph printed on it.
vec4 card( int which, vec2 n )
{
	if( n.x < 0.0 || n.y < 0.0 || n.x > 1.0 || n.y > 1.0 ) return vec4( 0.0 );
	vec2 q = abs( n - 0.5 ) * cellSize;
	vec2 hs = cellSize * 0.5;
	float r = min( hs.x, hs.y ) * 0.12;
	float dd = length( max( q - hs + r, 0.0 ) ) - r;
	float mask = 1.0 - smoothstep( -emPerPx, emPerPx, dd );
	vec3 base = mix( vec3( 0.09, 0.09, 0.1 ), vec3( 0.17, 0.17, 0.19 ), n.y );
	base *= n.y > 0.5 ? 1.0 : 0.85;
	vec4 g = which == 0 ? glyphA( n ) : glyphB( n );
	vec3 col = base * ( 1.0 - g.a ) + g.rgb;
	float line = 1.0 - smoothstep( 0.0, emPerPx * 1.5 + 0.004, abs( n.y - 0.5 ) * cellSize.y - 0.004 );
	col *= 1.0 - line * 0.85;
	return vec4( col, 1.0 ) * mask;
}

vec4 flip( vec2 n, float t, bool cards )
{
	// Top half: the new digit is revealed behind a flap carrying the old top half,
	// which folds down; then the new bottom half folds down over the old one.
	float sc;
	if( n.y >= 0.5 )
	{
		if( t < 0.5 )
		{
			sc = cos( t * PI );
			if( n.y <= 0.5 + 0.5 * sc )
			{
				vec2 src = vec2( n.x, 0.5 + ( n.y - 0.5 ) / max( sc, 1e-3 ) );
				vec4 c = cards ? card( 0, src ) : glyphA( src );
				c.rgb *= 0.55 + 0.45 * sc;
				return c;
			}
		}
		return cards ? card( 1, n ) : glyphB( n );
	}
	if( t >= 0.5 )
	{
		sc = -cos( t * PI );
		if( n.y >= 0.5 - 0.5 * sc )
		{
			vec2 src = vec2( n.x, 0.5 - ( 0.5 - n.y ) / max( sc, 1e-3 ) );
			vec4 c = cards ? card( 1, src ) : glyphB( src );
			c.rgb *= 0.55 + 0.45 * sc;
			return c;
		}
	}
	return cards ? card( 0, n ) : glyphA( n );
}

void main()
{
	float alpha = vMisc.z;
	cellMin  = vCell.xy;
	cellSize = max( vCell.zw - vCell.xy, vec2( 1e-4 ) );
	vec2 n   = ( vLocal - cellMin ) / cellSize;
	emPerPx  = length( fwidth( vLocal ) ) * 0.7071;

	if( uImage == 1 )
	{
		if( n.x < 0.0 || n.y < 0.0 || n.x > 1.0 || n.y > 1.0 ) discard;
		vec4 t = texture( uAtlas, mix( vUvB.xy, vUvB.zw, n ) );
		fragColor = vec4( t.rgb * t.a, t.a ) * alpha;
		return;
	}

	float t   = clamp( vMisc.x, 0.0, 1.0 );
	int tr    = int( vMisc.y + 0.5 );
	float seed = vMisc.w;
	bool cards = vMisc2.x > 0.5;
	vec4 col  = vec4( 0.0 );

	if( cards && ( t >= 1.0 || tr == 0 ) )
		col = card( 1, n );
	else if( cards && tr != 3 )
		col = card( 0, n ) * ( 1.0 - t ) + card( 1, n ) * t;
	else if( tr == 3 && t < 1.0 )
		col = flip( n, t, cards );
	else if( t >= 1.0 || tr == 0 )
		col = glyphB( n );
	else if( tr == 1 )// fade
		col = glyphA( n ) * ( 1.0 - t ) + glyphB( n ) * t;
	else if( tr == 2 )// roll (odometer)
	{
		float e = t * t * ( 3.0 - 2.0 * t );
		float inside = step( 0.0, n.y ) * step( n.y, 1.0 );
		col = ( glyphA( vec2( n.x, n.y - e ) ) * ( 1.0 - e * 0.6 ) + glyphB( vec2( n.x, n.y + ( 1.0 - e ) ) ) ) * inside;
	}
	else if( tr == 4 )// neon flicker
	{
		float f  = floor( uTime * 22.0 );
		float rA = hash( vec2( f, seed ) ), rB = hash( vec2( f + 0.37, seed + 7.3 ) );
		float onA = t < 0.45 ? step( t / 0.45, rA ) : 0.0;
		float pB  = clamp( ( t - 0.3 ) / 0.6, 0.0, 1.0 );
		float onB = t < 0.3 ? 0.0 : ( t > 0.9 ? 1.0 : step( 1.0 - pB, rB ) * ( 0.35 + 0.65 * pB ) );
		col = glyphA( n ) * onA + glyphB( n ) * onB;
	}
	else if( tr == 5 )// metal flow: the old number melts down, the new one fills up
	{
		float nx  = noise( vec2( n.x * 7.0, seed * 3.1 ) );
		float dy  = t * t * ( 0.25 + 1.1 * nx );
		vec4 a    = glyphA( vec2( n.x, n.y + dy ) ) * ( 1.0 - smoothstep( 0.35, 0.95, t ) );
		float nn  = noise( n * 5.0 + seed );
		float thr = n.y * 0.55 + nn * 0.45;
		float rev = smoothstep( thr - 0.06, thr + 0.06, t * 1.25 - 0.15 );
		col = a + glyphB( n ) * rev;
	}
	else if( tr == 6 )// particles: break apart and reform
	{
		float N = 16.0;
		float eA = smoothstep( 0.0, 0.55, t ), eB = 1.0 - smoothstep( 0.4, 1.0, t );
		vec2 bA = floor( n * N ), bB = floor( n * N );
		vec2 dA = vec2( hash( bA + seed ), hash( bA + seed + 3.1 ) ) - 0.5;
		vec2 dB = vec2( hash( bB + seed + 9.7 ), hash( bB + seed + 1.9 ) ) - 0.5;
		dA.y += 0.35;
		vec2 fa = fract( n * N ) - 0.5, fb = fa;
		float ma = step( max( abs( fa.x ), abs( fa.y ) ), 0.5 * ( 1.0 - eA ) + 0.08 );
		float mb = step( max( abs( fb.x ), abs( fb.y ) ), 0.5 * ( 1.0 - eB ) + 0.08 );
		vec4 a = glyphA( n - dA * eA * 1.6 ) * ( 1.0 - eA ) * ( eA > 0.02 ? ma : 1.0 );
		vec4 b = glyphB( n - dB * eB * 1.6 ) * ( 1.0 - eB ) * ( eB > 0.02 ? mb : 1.0 );
		col = a + b;
	}
	else if( tr == 7 )// zoom
	{
		float e = t * t * ( 3.0 - 2.0 * t );
		col = glyphA( 0.5 + ( n - 0.5 ) / ( 1.0 + e * 0.7 ) ) * ( 1.0 - e ) + glyphB( 0.5 + ( n - 0.5 ) / ( 0.55 + 0.45 * e ) ) * e;
	}
	col *= vMisc2.y;
	col.a = min( col.a, 1.0 );
	fragColor = col * alpha;
}
)";

// ---------------------------------------------------------------------------
// Bloom: downsample + separable gaussian blur
// ---------------------------------------------------------------------------
static const char kDownFS[] = R"(#version 410 core
uniform sampler2D uSrc;
uniform vec2 uTexel;// of the source
in vec2 vUV;
out vec4 fragColor;
void main()
{
	vec4 s = texture( uSrc, vUV + uTexel * vec2( -1.0, -1.0 ) ) + texture( uSrc, vUV + uTexel * vec2( 1.0, -1.0 ) )
	       + texture( uSrc, vUV + uTexel * vec2( -1.0, 1.0 ) ) + texture( uSrc, vUV + uTexel * vec2( 1.0, 1.0 ) );
	fragColor = s * 0.25;
}
)";

static const char kBlurFS[] = R"(#version 410 core
uniform sampler2D uSrc;
uniform vec2 uStep;// texel * direction
in vec2 vUV;
out vec4 fragColor;
void main()
{
	const float w[ 7 ] = float[]( 0.1650, 0.1507, 0.1147, 0.0727, 0.0383, 0.0168, 0.0061 );
	vec4 s = texture( uSrc, vUV ) * w[ 0 ];
	for( int i = 1; i < 7; ++i )
		s += ( texture( uSrc, vUV + uStep * float( i ) ) + texture( uSrc, vUV - uStep * float( i ) ) ) * w[ i ];
	fragColor = s / 0.9636;
}
)";

// ---------------------------------------------------------------------------
// Composite: background + text + glow + zero effects + tension pulses
// ---------------------------------------------------------------------------
static const char kCompositeFS[] = R"(#version 410 core
uniform sampler2D uText;
uniform sampler2D uBloom;
uniform sampler2D uBloom2;
uniform vec2 uRes;
uniform float uTime;   // seconds, scaled by background speed
uniform float uClock;  // real seconds
uniform int uBg;       // background, -1 = transparent
uniform vec3 uColA, uColB, uColC, uColD, uSolid;
uniform float uBgDim, uGlow, uTension, uPulse, uEdgePulse, uFade, uLedPx;
uniform int uLed;
uniform int uZeroFx;   // 0 none, 1 burst, 2 flash, 3 transform, 4 confetti
uniform float uZeroT;  // seconds since zero (< 0: not yet)
uniform vec2 uCenter;  // numbers centre (uv)
uniform int uProg;     // 0 none, 1 ring, 2 bar
uniform float uProgress, uProgAlpha, uProgR, uProgT;
uniform vec2 uProgC;   // ring centre (px)
uniform vec4 uBar;     // bar centre x, y, width, height (px)
in vec2 vUV;
out vec4 fragColor;

const float PI = 3.14159265;
float hash( vec2 p ) { return fract( sin( dot( p, vec2( 127.1, 311.7 ) ) ) * 43758.5453 ); }
float hash1( float n ) { return fract( sin( n * 91.345 ) * 47453.5453 ); }
float noise( vec2 p )
{
	vec2 i = floor( p ), f = fract( p );
	f = f * f * ( 3.0 - 2.0 * f );
	return mix( mix( hash( i ), hash( i + vec2( 1, 0 ) ), f.x ), mix( hash( i + vec2( 0, 1 ) ), hash( i + vec2( 1, 1 ) ), f.x ), f.y );
}
float fbm( vec2 p )
{
	float s = 0.0, a = 0.5;
	for( int i = 0; i < 5; ++i ) { s += a * noise( p ); p = p * 2.03 + 11.7; a *= 0.5; }
	return s;
}
vec3 hsv( float h, float s, float v ) { vec3 k = clamp( abs( mod( h * 6.0 + vec3( 0, 4, 2 ), 6.0 ) - 3.0 ) - 1.0, 0.0, 1.0 ); return v * mix( vec3( 1.0 ), k, s ); }

// One firework explosion: q relative to its centre, e seconds since it exploded.
vec3 burst( vec2 q, float e, vec3 col, float seed, float size )
{
	float fade = exp( -e * 1.3 );
	if( fade < 0.015 ) return vec3( 0.0 );
	q.y += e * e * 0.06;// gravity
	float R  = size * ( 1.0 - exp( -e * 3.2 ) );
	float a  = atan( q.y, q.x );
	float N  = 30.0;
	float ai = floor( a / ( 2.0 * PI ) * N + 0.5 );
	float ac = ai / N * 2.0 * PI;
	vec2 dir = vec2( cos( ac ), sin( ac ) );
	float rr = R * ( 0.8 + 0.35 * hash1( ai + seed * 7.0 ) );
	float d  = length( q - dir * rr );
	float tw = 0.65 + 0.35 * sin( e * 28.0 + ai * 3.0 );
	float spark = smoothstep( 0.011, 0.0, d ) * tw;
	float along = dot( q, dir );
	float streak = smoothstep( 0.0045, 0.0, abs( dot( q, vec2( -dir.y, dir.x ) ) ) ) * step( rr * 0.55, along ) * step( along, rr ) * ( along / max( rr, 1e-3 ) );
	vec3 c = col * ( spark * 1.7 + streak * 0.45 ) * fade;
	c += col * exp( -length( q ) * 9.0 ) * 0.35 * exp( -e * 4.0 );
	return c;
}

// A sky of fireworks launched in a loop.
vec3 fireworks( vec2 p, float t, int count, float period, float seed, float aspect, float top )
{
	vec3 c = vec3( 0.0 );
	for( int b = 0; b < 10; ++b )
	{
		if( b >= count ) break;
		float fb  = float( b );
		float ph  = t / period + hash1( fb * 3.7 + seed );
		float cyc = floor( ph );
		float lt  = fract( ph ) * period;
		float k   = cyc * 13.1 + fb * 7.7 + seed;
		vec2 ctr  = vec2( ( hash1( k ) - 0.5 ) * aspect * 0.85, top - 0.28 * hash1( k + 1.3 ) );
		vec3 col  = hsv( hash1( k + 2.9 ), 0.6, 1.0 );
		float rise = 0.8;
		if( lt < rise )
		{
			float y  = mix( -0.55, ctr.y, 1.0 - ( 1.0 - lt / rise ) * ( 1.0 - lt / rise ) );
			vec2 rp  = vec2( ctr.x, y );
			c += vec3( 1.0, 0.85, 0.6 ) * smoothstep( 0.006, 0.0, length( p - rp ) ) * 1.4;
			float below = rp.y - p.y;
			c += vec3( 1.0, 0.6, 0.3 ) * smoothstep( 0.003, 0.0, abs( p.x - rp.x ) ) * step( 0.0, below ) * smoothstep( 0.12, 0.0, below ) * 0.5;
		}
		else
			c += burst( p - ctr, lt - rise, col, k, 0.2 + 0.18 * hash1( k + 4.1 ) );
	}
	return c;
}

float snowfall( vec2 uv, float t, float aspect )
{
	float s = 0.0;
	for( int l = 0; l < 3; ++l )
	{
		float fl = float( l );
		float sc = 7.0 + fl * 7.0;
		vec2 q = vec2( uv.x * aspect, uv.y ) * sc + vec2( sin( t * 0.4 + fl * 2.0 ) * 0.6, t * ( 0.9 + fl * 0.45 ) );
		vec2 id = floor( q );
		vec2 f = fract( q ) - 0.5;
		float h = hash( id + fl * 19.0 );
		f.x += sin( t * 1.3 + h * 6.28 ) * 0.18;
		f -= ( vec2( hash( id + 3.1 ), hash( id + 5.7 ) ) - 0.5 ) * 0.5;
		float r = 0.09 - fl * 0.022;
		s += smoothstep( r, r * 0.3, length( f ) ) * step( 0.35, h ) * ( 0.45 + 0.28 * fl );
	}
	return s;
}

vec3 background( vec2 uv )
{
	float aspect = uRes.x / uRes.y;
	vec2 p = ( uv - 0.5 ) * vec2( aspect, 1.0 );
	float t = uTime;
	float vig = 1.0 - smoothstep( 0.45, 1.25, length( p * vec2( 0.8, 1.0 ) ) );
	vec3 c = uColD;
	if( uBg == 0 )
		return uSolid;
	if( uBg == 1 )// brick wall lit by the sign
	{
		vec2 b = uv * vec2( aspect, 1.0 ) * 11.0;
		b.x += mod( floor( b.y ), 2.0 ) * 0.5;
		vec2 f = fract( b );
		float mortar = smoothstep( 0.0, 0.06, f.x ) * smoothstep( 1.0, 0.94, f.x ) * smoothstep( 0.0, 0.1, f.y ) * smoothstep( 1.0, 0.9, f.y );
		float tone = 0.75 + 0.25 * hash( floor( b ) ) + 0.15 * noise( uv * 60.0 );
		c = vec3( 0.075, 0.055, 0.06 ) * tone * ( 0.35 + 0.65 * mortar );
		float lit = exp( -length( ( uv - uCenter ) * vec2( aspect * 0.8, 1.6 ) ) * 2.2 );
		c += uColC * lit * 0.22;
		return c * vig;
	}
	if( uBg == 2 )// flap board
	{
		vec2 g = uv * vec2( aspect, 1.0 ) * 26.0;
		float line = smoothstep( 0.04, 0.0, abs( fract( g.y ) - 0.5 ) - 0.46 );
		c = vec3( 0.045, 0.045, 0.05 ) + 0.012 * noise( uv * 300.0 );
		c *= 1.0 - line * 0.25;
		return c * ( 0.6 + 0.4 * vig );
	}
	if( uBg == 3 )// stars
	{
		c = uColD * 0.6 + uColB * 0.06 * fbm( p * 2.0 + t * 0.02 );
		for( int l = 0; l < 3; ++l )
		{
			float sc = 40.0 + float( l ) * 45.0;
			vec2 q = uv * vec2( aspect, 1.0 ) * sc + vec2( t * ( 0.3 + float( l ) * 0.5 ), 0.0 );
			vec2 id = floor( q );
			float h = hash( id + float( l ) * 17.0 );
			vec2 off = vec2( hash( id + 3.3 ), hash( id + 7.7 ) ) - 0.5;
			float d = length( fract( q ) - 0.5 - off * 0.6 );
			float tw = 0.6 + 0.4 * sin( uClock * ( 2.0 + h * 5.0 ) + h * 30.0 );
			c += vec3( 0.8, 0.9, 1.0 ) * step( 0.92, h ) * smoothstep( 0.12, 0.0, d ) * tw * ( 0.5 + float( l ) * 0.25 );
		}
		return c * ( 0.4 + 0.6 * vig );
	}
	if( uBg == 4 )// synthwave sun + grid
	{
		float hz = 0.38;
		vec3 sky = mix( uColD * 2.0, uColB * 0.35, smoothstep( hz, 1.0, uv.y ) );
		c = sky;
		vec2 sp = vec2( p.x, uv.y - 0.62 );
		float r = length( sp );
		if( uv.y > hz )
		{
			float stripes = step( 0.0, sin( ( uv.y - 0.62 ) * 90.0 + t * 2.0 ) ) + step( 0.6, uv.y );
			vec3 sun = mix( uColB, uColA, smoothstep( 0.45, 0.85, uv.y ) ) * 0.6;
			c = mix( c, sun, ( 1.0 - smoothstep( 0.27, 0.275, r ) ) * min( stripes, 1.0 ) );
			c += uColB * 0.25 * exp( -r * 4.0 );
		}
		else
		{
			float z = 0.3 / max( hz - uv.y, 0.001 );
			vec2 g = vec2( p.x * z, z + t * 1.5 );
			vec2 f = abs( fract( g ) - 0.5 );
			float w = 0.02 * z;
			float line = max( 1.0 - smoothstep( 0.0, w, 0.5 - f.x ), 1.0 - smoothstep( 0.0, w * 1.5, 0.5 - f.y ) );
			c = uColD * 0.8 + uColC * line * exp( -( hz - uv.y ) * 2.0 ) * 1.2;
			c += uColB * 0.35 * exp( -( hz - uv.y ) * 18.0 );
		}
		return c;
	}
	if( uBg == 5 )// aurora
	{
		c = uColD;
		for( int i = 0; i < 3; ++i )
		{
			float fi = float( i );
			float y = 0.55 + 0.12 * fi + 0.08 * sin( p.x * 2.0 + t * 0.3 + fi * 2.0 ) + 0.1 * fbm( vec2( p.x * 1.5 + t * 0.05, fi ) );
			float band = exp( -abs( uv.y - y ) * ( 9.0 + fi * 3.0 ) ) * ( 0.5 + 0.5 * fbm( vec2( p.x * 6.0 - t * 0.2, fi * 3.0 ) ) );
			c += mix( uColC, uColB, fi / 2.0 ) * band * 0.45;
		}
		c += vec3( 1.0 ) * step( 0.997, hash( floor( uv * uRes / 2.0 ) ) ) * 0.4 * smoothstep( 0.4, 1.0, uv.y );
		return c * ( 0.5 + 0.5 * vig );
	}
	if( uBg == 6 )// sweeping light rays
	{
		vec2 o = vec2( 0.0, -0.7 );
		vec2 d = p - o;
		float ang = atan( d.x, d.y );
		float rays = 0.0;
		for( int i = 0; i < 2; ++i )
		{
			float a0 = sin( t * ( 0.35 + 0.15 * float( i ) ) + float( i ) * 2.0 ) * 0.7;
			rays += exp( -pow( ( ang - a0 ) * 7.0, 2.0 ) );
		}
		rays += 0.25 * ( 0.5 + 0.5 * sin( ang * 18.0 + t ) );
		float haze = fbm( p * 3.0 + vec2( t * 0.05, 0.0 ) );
		c = uColD + uColC * rays * 0.16 * ( 0.6 + 0.6 * haze ) * smoothstep( 1.6, 0.0, length( d ) );
		return c * vig;
	}
	if( uBg == 7 )// bokeh
	{
		c = uColD * 1.2;
		for( int i = 0; i < 26; ++i )
		{
			float fi = float( i );
			vec2 pos = vec2( hash1( fi ) * 2.0 - 1.0, hash1( fi + 5.0 ) * 1.2 - 0.6 ) * vec2( aspect * 0.55, 1.0 );
			pos.y += sin( t * 0.2 + fi ) * 0.05;
			pos.x += cos( t * 0.15 + fi * 1.7 ) * 0.05;
			float r = 0.04 + 0.09 * hash1( fi + 9.0 );
			float dd = length( p - pos );
			float disc = smoothstep( r, r * 0.85, dd ) * ( 0.6 + 0.4 * smoothstep( r * 0.5, r, dd ) );
			c += mix( uColA, uColC, hash1( fi + 2.0 ) ) * disc * ( 0.12 + 0.1 * hash1( fi + 3.0 ) );
		}
		return c * ( 0.5 + 0.5 * vig );
	}
	if( uBg == 8 )// plasma
	{
		float v = sin( p.x * 4.0 + t ) + sin( p.y * 5.0 - t * 1.3 ) + sin( ( p.x + p.y ) * 3.0 + t * 0.7 ) + sin( length( p ) * 8.0 - t * 2.0 );
		c = hsv( fract( v * 0.12 + t * 0.03 ), 0.75, 0.32 );
		return c * ( 0.55 + 0.45 * vig );
	}
	if( uBg == 9 )// tunnel
	{
		float r = length( p ), a = atan( p.y, p.x );
		float z = 0.3 / max( r, 0.02 ) + t * 0.8;
		float rings = smoothstep( 0.42, 0.5, abs( fract( z ) - 0.5 ) );
		float spokes = smoothstep( 0.46, 0.5, abs( fract( a / PI * 8.0 ) - 0.5 ) );
		c = uColD + mix( uColB, uColC, fract( z * 0.1 ) ) * ( rings + spokes * 0.5 ) * smoothstep( 0.0, 0.5, r ) * 0.4;
		return c;
	}
	if( uBg == 10 )// liquid metal waves
	{
		vec2 q = p * 1.6;
		float f = fbm( q + vec2( fbm( q + t * 0.1 ), fbm( q - t * 0.08 + 3.0 ) ) );
		float sh = pow( abs( sin( f * 9.0 ) ), 6.0 );
		c = uColD + uColB * f * 0.25 + uColA * sh * 0.12;
		return c * ( 0.5 + 0.5 * vig );
	}
	if( uBg == 11 )// LED panel: dark dots
	{
		vec2 cell = uv * uRes / uLedPx;
		float dd = length( fract( cell ) - 0.5 );
		c = uColD * 0.8 + vec3( 0.03 ) * smoothstep( 0.4, 0.3, dd );
		return c;
	}
	if( uBg == 13 )// snowy night: sky, moon, hills with pines, falling snow
	{
		c = mix( uColD * 1.4, mix( uColD, vec3( 0.02, 0.05, 0.16 ), 0.7 ), smoothstep( 0.0, 1.0, uv.y ) );
		vec2 mp = vec2( aspect * 0.4, 0.37 );
		float md = length( p - mp );
		c += vec3( 0.95, 0.95, 0.85 ) * smoothstep( 0.06, 0.055, md ) * 0.9 + vec3( 0.5, 0.6, 0.8 ) * exp( -md * 6.0 ) * 0.25;
		c += vec3( 1.0 ) * step( 0.996, hash( floor( uv * uRes / 2.0 ) ) ) * 0.5 * smoothstep( 0.0, 0.4, p.y );
		float h1 = -0.35 + 0.05 * sin( p.x * 2.1 + 0.5 ) + 0.03 * sin( p.x * 5.3 );
		float h2 = -0.43 + 0.04 * sin( p.x * 1.6 + 2.0 ) + 0.02 * sin( p.x * 7.0 );
		// pines on the far hill
		float cell = floor( p.x * 9.0 );
		float tx = ( fract( p.x * 9.0 ) - 0.5 ) / 9.0;
		float th = 0.06 + 0.07 * hash1( cell );
		float base = -0.35 + 0.05 * sin( ( cell + 0.5 ) / 9.0 * 2.1 + 0.5 ) + 0.03 * sin( ( cell + 0.5 ) / 9.0 * 5.3 );
		float tree = step( 0.45, hash1( cell + 7.0 ) ) * step( base, p.y ) * step( p.y, base + th ) * step( abs( tx ), ( base + th - p.y ) * 0.32 );
		vec3 farHill = vec3( 0.55, 0.62, 0.78 ) * ( 0.75 + 0.25 * smoothstep( h1 - 0.15, h1, p.y ) );
		if( p.y < h1 ) c = farHill;
		c = mix( c, vec3( 0.03, 0.08, 0.08 ), tree );
		if( p.y < h2 ) c = vec3( 0.75, 0.8, 0.92 ) * ( 0.85 + 0.15 * smoothstep( h2 - 0.2, h2, p.y ) );
		c += vec3( 0.95, 0.97, 1.0 ) * snowfall( uv, t, aspect );
		return c;
	}
	if( uBg == 14 )// fireworks over a skyline
	{
		c = mix( uColD * 1.5 + vec3( 0.03, 0.02, 0.06 ), uColD * 0.5, smoothstep( 0.0, 1.0, uv.y ) );
		c += fireworks( p, t, 6, 3.2, 1.0, aspect, 0.38 ) * 0.9;
		// skyline
		float bx = floor( p.x * 14.0 );
		float bh = -0.36 + 0.13 * hash1( bx * 1.7 ) + 0.06 * step( 0.85, hash1( bx + 3.0 ) );
		if( p.y < bh )
		{
			c = vec3( 0.012, 0.012, 0.025 );
			vec2 w = vec2( fract( p.x * 14.0 ) * 6.0, ( p.y + 1.0 ) * 70.0 );
			vec2 wid = floor( w );
			float win = step( 0.25, fract( w.x ) ) * step( fract( w.x ), 0.75 ) * step( 0.3, fract( w.y ) ) * step( fract( w.y ), 0.75 );
			c += vec3( 1.0, 0.8, 0.45 ) * win * step( 0.72, hash( wid + bx * 9.0 ) ) * 0.35 * step( p.y, bh - 0.015 );
		}
		c += uColC * 0.06 * exp( -abs( p.y + 0.36 ) * 12.0 );
		return c;
	}
	if( uBg == 15 )// Christmas lights: garlands of twinkling bulbs + warm bokeh
	{
		c = uColD * 1.3 + uColB * 0.05 * fbm( p * 2.0 + t * 0.03 );
		for( int i = 0; i < 14; ++i )
		{
			float fi = float( i );
			vec2 pos = vec2( hash1( fi * 2.1 ) * 2.0 - 1.0, hash1( fi + 5.5 ) * 1.1 - 0.6 ) * vec2( aspect * 0.55, 1.0 );
			float r = 0.05 + 0.08 * hash1( fi + 9.0 );
			float dd = length( p - pos );
			vec3 bc = i % 3 == 0 ? uColA : ( i % 3 == 1 ? uColB : uColC );
			c += bc * smoothstep( r, r * 0.8, dd ) * 0.08;
		}
		const vec3 bulbs[ 4 ] = vec3[]( vec3( 1.0, 0.15, 0.1 ), vec3( 0.15, 0.9, 0.3 ), vec3( 1.0, 0.75, 0.2 ), vec3( 0.25, 0.5, 1.0 ) );
		for( int g = 0; g < 2; ++g )
		{
			float fg = float( g );
			float span = 0.55 + 0.25 * fg;
			float x = p.x / span + fg * 0.5;
			float fx = fract( x ) * 2.0 - 1.0;
			float y0 = 0.47 - fg * 0.1;
			float wire = y0 - 0.1 * ( 1.0 - fx * fx );
			c = mix( c, vec3( 0.02, 0.05, 0.02 ), smoothstep( 0.004, 0.0, abs( p.y - wire ) ) * 0.9 );
			float nb = 7.0;
			float bi = floor( fract( x ) * nb );
			float bxl = ( bi + 0.5 ) / nb;
			float bfx = bxl * 2.0 - 1.0;
			vec2 bp = vec2( ( floor( x ) + bxl - fg * 0.5 ) * span, y0 - 0.1 * ( 1.0 - bfx * bfx ) - 0.022 );
			float id = floor( x ) * nb + bi + fg * 31.0;
			vec3 bc = bulbs[ int( mod( id, 4.0 ) ) ];
			float tw = 0.55 + 0.45 * sin( uClock * ( 1.5 + hash1( id ) * 2.5 ) + hash1( id + 3.0 ) * 6.28 );
			vec2 dq = ( p - bp ) * vec2( 1.0, 0.75 );
			float db = length( dq );
			c += bc * ( smoothstep( 0.016, 0.01, db ) * 1.3 + exp( -db * 28.0 ) * 0.55 ) * tw;
		}
		return c * ( 0.6 + 0.4 * vig );
	}
	if( uBg == 16 )// champagne: warm gradient with rising bubbles
	{
		c = mix( uColD * 1.2, uColB * 0.32, smoothstep( -0.1, 1.0, uv.y ) );
		for( int l = 0; l < 3; ++l )
		{
			float fl = float( l );
			float sc = 6.0 + fl * 6.0;
			vec2 q = vec2( uv.x * aspect, uv.y ) * sc - vec2( 0.0, t * ( 0.6 + fl * 0.35 ) );
			vec2 id = floor( q );
			vec2 f = fract( q ) - 0.5;
			float h = hash( id + fl * 11.0 );
			f.x += sin( t * 2.0 + h * 6.28 + q.y ) * 0.12;
			float r = 0.08 + 0.12 * hash( id + 4.0 );
			float d = length( f );
			float ring = smoothstep( r, r - 0.03, d ) - smoothstep( r - 0.04, r - 0.09, d ) * 0.7;
			float hl = smoothstep( 0.03, 0.0, length( f - vec2( -r * 0.35, r * 0.35 ) ) );
			c += mix( uColA, vec3( 1.0 ), 0.4 ) * ( ring * 0.35 + hl * 0.6 ) * step( 0.5, h ) * ( 0.5 + 0.3 * fl );
		}
		c += vec3( 1.0, 0.9, 0.7 ) * step( 0.997, hash( floor( uv * uRes / 2.0 ) + floor( uClock * 3.0 ) ) ) * 0.6;
		return c * ( 0.6 + 0.4 * vig );
	}
	if( uBg == 17 )// disco: mirror-ball reflections + sweeping beams
	{
		c = uColD;
		float ang = t * 0.25;
		mat2 rot = mat2( cos( ang ), -sin( ang ), sin( ang ), cos( ang ) );
		vec2 q = rot * ( p * vec2( 1.0, 1.25 ) ) * 7.0;
		vec2 id = floor( q );
		vec2 f = fract( q ) - 0.5;
		float h = hash( id );
		float spot = smoothstep( 0.2, 0.08, length( f ) ) * step( 0.55, h );
		c += hsv( fract( h * 3.0 + t * 0.05 ), 0.6, 1.0 ) * spot * ( 0.35 + 0.25 * sin( uClock * 3.0 + h * 20.0 ) );
		for( int i = 0; i < 3; ++i )
		{
			float fi = float( i );
			vec2 o = vec2( ( fi - 1.0 ) * 0.5 * aspect, 0.6 );
			vec2 d = p - o;
			float a0 = sin( t * ( 0.5 + fi * 0.2 ) + fi * 2.0 ) * 0.6;
			float a = atan( d.x, -d.y );
			c += hsv( fi / 3.0 + t * 0.03, 0.7, 1.0 ) * exp( -pow( ( a - a0 ) * 10.0, 2.0 ) ) * 0.18 * smoothstep( 1.8, 0.2, length( d ) );
		}
		return c * ( 0.6 + 0.4 * vig );
	}
	if( uBg == 18 )// keynote: deep radial gradient with a slow light sweep
	{
		float r = length( p * vec2( 0.75, 1.0 ) );
		c = mix( uColD * 2.2 + uColB * 0.03, uColD * 0.35, smoothstep( 0.0, 1.1, r ) );
		float sweep = p.x * 0.55 + p.y - ( fract( t * 0.035 ) * 4.0 - 2.0 );
		c += uColB * exp( -sweep * sweep * 5.0 ) * 0.045;
		c += uColC * exp( -length( ( uv - vec2( 0.5, 1.05 ) ) * vec2( aspect * 0.6, 1.5 ) ) * 2.5 ) * 0.08;
		c += ( hash( uv * uRes + fract( uClock ) ) - 0.5 ) * 0.008;
		return c;
	}
	if( uBg == 19 )// circuit: grid with travelling data pulses and blinking nodes
	{
		c = uColD * ( 0.6 + 0.6 * vig );
		float sc = 9.0;
		vec2 g = vec2( uv.x * aspect, uv.y ) * sc;
		vec2 id = floor( g ), f = fract( g );
		float px = sc / uRes.y;
		float lx = smoothstep( px * 1.5, 0.0, abs( f.y ) ) * step( 0.5, hash( vec2( id.y, 3.0 ) ) );// horizontal traces
		float ly = smoothstep( px * 1.5, 0.0, abs( f.x ) ) * step( 0.6, hash( vec2( id.x, 7.0 ) ) );// vertical traces
		c += uColC * ( lx + ly ) * 0.09;
		float sp = 0.12 + 0.2 * hash( vec2( id.y, 1.0 ) );
		float head = fract( t * sp + hash( vec2( id.y, 9.0 ) ) ) * ( aspect * sc + 4.0 ) - 2.0;
		float dx = g.x - head;
		c += uColC * lx * exp( -max( -dx, 0.0 ) * 1.2 ) * step( dx, 0.0 ) * 0.9;
		float spv = 0.1 + 0.2 * hash( vec2( id.x, 2.0 ) );
		float headv = fract( t * spv + hash( vec2( id.x, 5.0 ) ) ) * ( sc + 4.0 ) - 2.0;
		float dy = g.y - headv;
		c += uColB * ly * exp( -max( -dy, 0.0 ) * 1.2 ) * step( dy, 0.0 ) * 0.7;
		float node = smoothstep( 0.09, 0.05, length( f - 0.0 ) ) + smoothstep( 0.09, 0.05, length( f - vec2( 1.0, 0.0 ) ) );
		c += uColC * node * step( 0.7, hash( id ) ) * ( 0.25 + 0.35 * step( 0.5, sin( uClock * 2.0 + hash( id + 1.0 ) * 30.0 ) ) );
		return c;
	}
	if( uBg == 20 )// gradient mesh: soft brand-colour blobs drifting
	{
		vec2 q1 = vec2( sin( t * 0.11 ) * 0.7, cos( t * 0.09 ) * 0.4 );
		vec2 q2 = vec2( cos( t * 0.07 + 1.0 ) * 0.8, sin( t * 0.12 + 2.0 ) * 0.45 );
		vec2 q3 = vec2( sin( t * 0.05 + 4.0 ) * 0.6, cos( t * 0.08 + 3.0 ) * 0.5 );
		float w1 = 1.0 / ( 0.05 + dot( p - q1, p - q1 ) );
		float w2 = 1.0 / ( 0.05 + dot( p - q2, p - q2 ) );
		float w3 = 1.0 / ( 0.05 + dot( p - q3, p - q3 ) );
		float w0 = 1.6;
		c = ( uColD * w0 + uColC * 0.75 * w1 + uColB * 0.45 * w2 + mix( uColC, uColD, 0.5 ) * w3 ) / ( w0 + w1 + w2 + w3 );
		c *= 0.8;
		c += ( hash( uv * uRes + fract( uClock ) ) - 0.5 ) * 0.012;
		return c;
	}
	if( uBg == 21 )// geometric: slowly rotating outlined polygons
	{
		c = mix( uColD * 1.6, uColD * 0.6, smoothstep( 0.0, 1.2, length( p ) ) );
		for( int i = 0; i < 7; ++i )
		{
			float fi = float( i );
			vec2 ctr = vec2( ( hash1( fi * 3.1 ) - 0.5 ) * aspect * 1.1, ( hash1( fi + 1.7 ) - 0.5 ) * 1.1 );
			ctr += vec2( sin( t * 0.05 + fi ), cos( t * 0.04 + fi * 2.0 ) ) * 0.05;
			float ang = t * ( 0.03 + 0.04 * hash1( fi + 4.0 ) ) * ( mod( fi, 2.0 ) * 2.0 - 1.0 ) + fi;
			vec2 q = p - ctr;
			q = mat2( cos( ang ), -sin( ang ), sin( ang ), cos( ang ) ) * q;
			float nside = i % 2 == 0 ? 3.0 : 6.0;
			float a = atan( q.y, q.x );
			float seg = 2.0 * PI / nside;
			float d = cos( floor( 0.5 + a / seg ) * seg - a ) * length( q );
			float rad = 0.12 + 0.25 * hash1( fi + 8.0 );
			float edge = smoothstep( 0.004, 0.0, abs( d - rad ) );
			c += uColC * edge * 0.22 + uColB * step( d, rad ) * 0.015;
		}
		return c;
	}
	if( uBg == 22 )// clean light
	{
		c = mix( uColD, vec3( 1.0 ), smoothstep( -0.6, 0.8, p.y - p.x * 0.2 ) * 0.5 );
		vec2 a1 = vec2( sin( t * 0.07 ) * 0.6 + 0.4, cos( t * 0.05 ) * 0.3 - 0.2 );
		c -= ( vec3( 1.0 ) - uColB ) * exp( -length( p - a1 ) * 2.5 ) * 0.05;
		float stripe = smoothstep( 0.0015, 0.0, abs( fract( ( p.x + p.y ) * 3.0 + t * 0.02 ) - 0.5 ) - 0.497 );
		c -= stripe * 0.008;
		return c;
	}
	// 12 soft gradient blobs
	vec2 a1 = vec2( sin( t * 0.13 ), cos( t * 0.11 ) ) * 0.5;
	vec2 a2 = vec2( cos( t * 0.09 + 2.0 ), sin( t * 0.12 + 1.0 ) ) * 0.6;
	c = uColD + uColB * 0.16 * exp( -length( p - a1 ) * 2.2 ) + uColC * 0.12 * exp( -length( p - a2 ) * 2.0 );
	c += 0.01 * ( hash( uv * uRes + fract( uClock ) ) - 0.5 );
	return c;
}

void main()
{
	vec2 uv = vUV;
	float aspect = uRes.x / uRes.y;
	vec2 pc = ( uv - uCenter ) * vec2( aspect, 1.0 );
	float zt = uZeroT;

	// Shockwave ("transform"): bends the text layer around an expanding ring.
	vec2 suv = uv;
	if( uZeroFx == 3 && zt >= 0.0 && zt < 2.5 )
	{
		float r = zt * 1.1;
		float dd = length( pc ) - r;
		float w = exp( -dd * dd * 60.0 ) * ( 1.0 - zt / 2.5 );
		suv -= normalize( pc + 1e-5 ) / vec2( aspect, 1.0 ) * w * 0.04;
	}

	vec4 txt;
	vec3 glow;
	if( uLed == 1 )
	{
		vec2 cell = suv * uRes / uLedPx;
		vec2 cc = ( floor( cell ) + 0.5 ) * uLedPx / uRes;
		float dd = length( fract( cell ) - 0.5 );
		float dotm = smoothstep( 0.42, 0.3, dd );
		txt = texture( uText, cc ) * dotm;
		txt.rgb *= 1.25;
	}
	else
		txt = texture( uText, suv );
	glow = ( texture( uBloom, suv ).rgb * 0.75 + texture( uBloom2, suv ).rgb * 0.9 ) * uGlow;
	glow *= 1.0 + uTension * 0.8 + uPulse * 1.2;

	vec3 bg = vec3( 0.0 );
	if( uBg >= 0 )
		bg = background( uv ) * uBgDim * ( 1.0 + uPulse * 0.35 );

	// Edge pulse (last seconds)
	vec2 e2 = abs( uv - 0.5 ) * 2.0;
	float edge = pow( max( e2.x, e2.y ), 6.0 ) * uEdgePulse;
	vec3 fx = uColC * edge * 0.9 + uColC * uPulse * 0.06 * ( 1.0 - length( uv - 0.5 ) );

	if( zt >= 0.0 )
	{
		if( uZeroFx == 1 )// light burst
		{
			float a = atan( pc.y, pc.x );
			float r = length( pc );
			float rays = pow( 0.5 + 0.5 * sin( a * 14.0 + zt * 1.5 ), 6.0 ) + pow( 0.5 + 0.5 * sin( a * 9.0 - zt * 2.0 + 1.0 ), 8.0 );
			float fade = exp( -zt * 0.9 );
			fx += uColC * rays * fade * exp( -r * 1.4 ) * 0.6;
			float ring = exp( -pow( ( r - zt * 1.4 ) * 12.0, 2.0 ) ) * exp( -zt * 1.5 );
			fx += mix( uColC, vec3( 1.0 ), 0.5 ) * ring * 0.9;
			fx += vec3( 1.0 ) * exp( -zt * 7.0 ) * 0.45;
			for( int i = 0; i < 40; ++i )
			{
				float fi = float( i );
				float ang = hash1( fi ) * 2.0 * PI;
				float sp = 0.5 + hash1( fi + 3.0 ) * 1.3;
				vec2 pos = vec2( cos( ang ), sin( ang ) ) * sp * zt * ( 1.0 - zt * 0.08 );
				pos.y -= zt * zt * 0.08;
				float d = length( pc - pos );
				fx += mix( uColA, vec3( 1.0 ), hash1( fi + 1.0 ) ) * smoothstep( 0.012, 0.0, d ) * exp( -zt * 0.7 ) * 1.5;
			}
		}
		else if( uZeroFx == 2 )// flash
			fx += vec3( 1.0 ) * exp( -zt * 3.0 ) * 1.2;
		else if( uZeroFx == 3 )// transform: ring + soft flash
		{
			float r = length( pc );
			float ring = exp( -pow( ( r - zt * 1.1 ) * 14.0, 2.0 ) ) * exp( -zt * 1.0 );
			fx += uColC * ring * 1.3 + vec3( 1.0 ) * exp( -zt * 5.0 ) * 0.5;
		}
		else if( uZeroFx == 5 )// fireworks: a big burst at the centre, then a sky full
		{
			fx += burst( pc, zt, mix( uColC, vec3( 1.0 ), 0.3 ), 3.0, 0.55 ) * 1.3;
			fx += burst( pc + vec2( 0.35 * aspect * 0.5, -0.12 ), zt - 0.35, hsv( 0.95, 0.6, 1.0 ), 5.0, 0.35 );
			fx += burst( pc + vec2( -0.4 * aspect * 0.5, -0.18 ), zt - 0.6, hsv( 0.55, 0.6, 1.0 ), 7.0, 0.35 );
			fx += fireworks( ( uv - 0.5 ) * vec2( aspect, 1.0 ), zt + 0.8, 8, 2.2, 11.0, aspect, 0.4 ) * smoothstep( 14.0, 9.0, zt );
			fx += vec3( 1.0 ) * exp( -zt * 6.0 ) * 0.5;
		}
		else if( uZeroFx == 4 )// confetti
		{
			for( int l = 0; l < 3; ++l )
			{
				float fl = float( l );
				float sc = 9.0 + fl * 5.0;
				vec2 q = uv * vec2( aspect, 1.0 ) * sc;
				float fall = zt * ( 1.2 + fl * 0.4 ) * sc * 0.25;
				q.y += fall - sc * 1.2;
				vec2 id = floor( q );
				if( id.y < 0.0 ) continue;
				float h = hash( id + fl * 31.0 );
				if( h < 0.55 ) continue;
				vec2 f = fract( q ) - 0.5;
				f.x += sin( zt * 3.0 + h * 20.0 ) * 0.2;
				float ang = zt * ( 3.0 + h * 6.0 ) + h * 10.0;
				mat2 rot = mat2( cos( ang ), -sin( ang ), sin( ang ), cos( ang ) );
				vec2 g = rot * f;
				float flipw = abs( cos( zt * ( 4.0 + h * 5.0 ) ) );
				float m = step( abs( g.x ), 0.12 * flipw + 0.02 ) * step( abs( g.y ), 0.06 );
				vec3 col = hsv( hash( id + 7.0 ), 0.75, 1.0 );
				fx += col * m * smoothstep( 9.0, 6.0, zt );
			}
			fx += vec3( 1.0 ) * exp( -zt * 5.0 ) * 0.4;
		}
	}

	// progress ring / bar (premultiplied layer between background and text)
	vec4 pl = vec4( 0.0 );
	if( uProg != 0 )
	{
		vec2 px = uv * uRes;
		vec3 fillC = mix( uColC, uColA, 0.15 );
		vec3 trackC = mix( uColA, uColD, 0.75 );
		float aa = 1.0;
		if( uProg == 1 )
		{
			vec2 d = px - uProgC;
			float r = length( d );
			float band = 1.0 - smoothstep( uProgT * 0.5 - aa, uProgT * 0.5 + aa, abs( r - uProgR ) );
			float ang = atan( d.x, d.y );// 0 at the top, clockwise
			float f = fract( ang / ( 2.0 * PI ) + 1.0 );
			float on = smoothstep( uProgress + 0.0015, uProgress - 0.0015, f );
			vec2 hp = uProgC + vec2( sin( uProgress * 2.0 * PI ), cos( uProgress * 2.0 * PI ) ) * uProgR;
			float head = 1.0 - smoothstep( uProgT * 0.5 - aa, uProgT * 0.5 + aa, length( px - hp ) );
			vec3 cc = mix( trackC, fillC, on );
			float a2 = band * mix( 0.35, 1.0, on );
			pl = vec4( cc * a2, a2 );
			pl = mix( pl, vec4( fillC, 1.0 ), head * step( 0.001, uProgress ) );
			pl.rgb += fillC * exp( -abs( r - uProgR ) / ( uProgT * 1.2 ) ) * 0.35 * on * uGlow;
		}
		else
		{
			vec2 d = abs( px - uBar.xy ) - uBar.zw * 0.5;
			float rr = uBar.w * 0.5;
			float sd = length( max( d + rr, 0.0 ) ) - rr + min( max( d.x + rr, d.y + rr ), 0.0 );
			float inside = 1.0 - smoothstep( -aa, aa, sd );
			float fx0 = ( px.x - ( uBar.x - uBar.z * 0.5 ) ) / uBar.z;
			float on = step( fx0, uProgress );
			vec3 cc = mix( trackC, fillC, on );
			float a2 = inside * mix( 0.35, 1.0, on );
			pl = vec4( cc * a2, a2 );
		}
		pl *= uProgAlpha;
	}

	vec3 under = bg * ( 1.0 - pl.a ) + pl.rgb;
	vec3 col = under * ( 1.0 - txt.a ) + txt.rgb + glow + fx;
	float a = 1.0;
	if( uBg < 0 )
	{
		vec3 extra = glow + fx;
		a = clamp( max( max( txt.a, pl.a ), max( extra.r, max( extra.g, extra.b ) ) ), 0.0, 1.0 );
		col = min( col, vec3( a ) );
	}
	fragColor = vec4( col, a ) * uFade;
}
)";

}// namespace cda
