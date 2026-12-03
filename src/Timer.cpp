#include "Timer.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace cda
{
static std::string TwoDigits( long long v )
{
	char b[ 32 ];
	std::snprintf( b, sizeof( b ), "%02lld", v );
	return b;
}

std::string FormatSeconds( double seconds, int format, bool leadingZero, bool roundUp )
{
	if( seconds < 0 )
		seconds = 0;
	char buf[ 64 ];
	if( format == FMT_MS_TENTHS )
	{
		long long tenths = roundUp ? (long long)std::ceil( seconds * 10.0 - 1e-6 ) : (long long)std::floor( seconds * 10.0 + 1e-6 );
		long long s      = tenths / 10;
		long long m      = s / 60;
		std::snprintf( buf, sizeof( buf ), leadingZero ? "%02lld:%02lld.%lld" : "%lld:%02lld.%lld", m, s % 60, tenths % 10 );
		return buf;
	}
	long long s = roundUp ? (long long)std::ceil( seconds - 1e-6 ) : (long long)std::floor( seconds + 1e-6 );
	long long d = s / 86400, h = ( s / 3600 ) % 24, H = s / 3600, m = ( s / 60 ) % 60, M = s / 60, ss = s % 60;
	switch( format )
	{
	case FMT_HMS:
		std::snprintf( buf, sizeof( buf ), leadingZero ? "%02lld:%02lld:%02lld" : "%lld:%02lld:%02lld", H, m, ss );
		return buf;
	case FMT_MS:
		std::snprintf( buf, sizeof( buf ), leadingZero ? "%02lld:%02lld" : "%lld:%02lld", M, ss );
		return buf;
	case FMT_S:
		std::snprintf( buf, sizeof( buf ), leadingZero ? "%02lld" : "%lld", s );
		return buf;
	case FMT_DAYS:
		std::snprintf( buf, sizeof( buf ), "%lldd %02lld:%02lld:%02lld", d, h, m, ss );
		return buf;
	default:
		if( d > 0 )
			std::snprintf( buf, sizeof( buf ), "%lldd %02lld:%02lld:%02lld", d, h, m, ss );
		else if( H > 0 )
			std::snprintf( buf, sizeof( buf ), leadingZero ? "%02lld:%02lld:%02lld" : "%lld:%02lld:%02lld", H, m, ss );
		else
			std::snprintf( buf, sizeof( buf ), leadingZero ? "%02lld:%02lld" : "%lld:%02lld", M, ss );
		return buf;
	}
}

static std::vector< double > SplitNumbers( const std::string& text, const char* seps )
{
	std::vector< double > out;
	std::string cur;
	auto flush = [ & ]() {
		if( !cur.empty() )
			out.push_back( std::atof( cur.c_str() ) );
		cur.clear();
	};
	for( char c : text )
	{
		if( ( c >= '0' && c <= '9' ) || c == '.' )
			cur += c;
		else if( std::strchr( seps, c ) )
		{
			if( cur.empty() )
				out.push_back( 0 );
			flush();
		}
		else if( c == ' ' || c == '\t' )
			flush();
		else
			return {};// invalid character
	}
	flush();
	return out;
}

double ParseDuration( const std::string& text )
{
	auto v = SplitNumbers( text, ":hms'\"" );
	if( v.empty() || v.size() > 3 )
		return -1;
	double s = 0;
	for( double x : v )
		s = s * 60.0 + x;
	return s;
}

double ParseTargetTime( const std::string& textIn, double nowEpoch )
{
	std::string text = textIn;
	// trim
	while( !text.empty() && ( text.back() == ' ' || text.back() == '\t' ) )
		text.pop_back();
	size_t p = 0;
	while( p < text.size() && ( text[ p ] == ' ' || text[ p ] == '\t' ) )
		++p;
	text = text.substr( p );
	if( text.empty() )
		return -1;

	time_t now = (time_t)nowEpoch;
	std::tm tmNow{};
#ifdef _WIN32
	localtime_s( &tmNow, &now );
#else
	localtime_r( &now, &tmNow );
#endif
	std::tm t = tmNow;
	t.tm_isdst = -1;

	std::string datePart, timePart = text;
	size_t sp = text.find_first_of( " T" );
	if( sp != std::string::npos )
	{
		datePart = text.substr( 0, sp );
		timePart = text.substr( sp + 1 );
		while( !timePart.empty() && timePart[ 0 ] == ' ' )
			timePart.erase( 0, 1 );
	}

	bool hasDate = false;
	if( !datePart.empty() )
	{
		int a = 0, b = 0, c = 0;
		if( std::sscanf( datePart.c_str(), "%d-%d-%d", &a, &b, &c ) == 3 && a > 1900 )
		{
			t.tm_year = a - 1900, t.tm_mon = b - 1, t.tm_mday = c;
			hasDate = true;
		}
		else if( std::sscanf( datePart.c_str(), "%d/%d/%d", &a, &b, &c ) == 3 && c > 1900 )
		{
			t.tm_year = c - 1900, t.tm_mon = b - 1, t.tm_mday = a;// day/month/year
			hasDate = true;
		}
		else if( std::sscanf( datePart.c_str(), "%d.%d.%d", &a, &b, &c ) == 3 && c > 1900 )
		{
			t.tm_year = c - 1900, t.tm_mon = b - 1, t.tm_mday = a;
			hasDate = true;
		}
		else
			return -1;
	}

	auto hms = SplitNumbers( timePart, ":hH." );
	if( hms.empty() || hms.size() > 3 )
		return -1;
	t.tm_hour = (int)hms[ 0 ];
	t.tm_min  = hms.size() > 1 ? (int)hms[ 1 ] : 0;
	t.tm_sec  = hms.size() > 2 ? (int)hms[ 2 ] : 0;
	if( t.tm_hour > 24 || t.tm_min > 59 || t.tm_sec > 59 )
		return -1;

	double target = (double)std::mktime( &t );
	if( target < 0 )
		return -1;
	if( !hasDate )
	{
		while( target <= nowEpoch )
		{
			t.tm_mday += 1;
			t.tm_isdst = -1;
			target     = (double)std::mktime( &t );
		}
	}
	return target;
}

// ---------------------------------------------------------------------------

void Timer::SetMode( int m )
{
	if( m == mode )
		return;
	mode = m;
	Restart();
}

void Timer::SetDuration( double s )
{
	if( s < 0 )
		s = 0;
	double delta = s - duration;
	duration     = s;
	if( mode != MODE_COUNTDOWN )
		return;
	if( !started )
		value = previous = span = duration;
	else if( value > 0 )// running: the remaining time follows the change
	{
		value    = std::max( 0.0, value + delta );
		previous = value;
		span     = std::max( 1.0, span + delta );
	}
}

void Timer::SetTarget( const std::string& text )
{
	if( text == targetText )
		return;
	targetText      = text;
	needTargetParse = true;
	targetOffset    = 0;
}

void Timer::Restart()
{
	rate    = 1.0;
	started = autoStart || mode == MODE_TO_TIME || mode == MODE_CLOCK;
	running = started;
	switch( mode )
	{
	case MODE_COUNTDOWN:
		value = previous = span = duration;
		break;
	case MODE_TO_TIME:
		span            = 0;
		needTargetParse = true;
		targetOffset    = 0;
		break;
	default:
		value = previous = span = 0;
		break;
	}
}

void Timer::StartPause()
{
	if( mode == MODE_TO_TIME || mode == MODE_CLOCK )
		return;
	running = !running;
	started = true;
}

void Timer::Start()
{
	running = true;
	started = true;
}

void Timer::AddSeconds( double s )
{
	switch( mode )
	{
	case MODE_COUNTDOWN:
		value += s;
		span = std::max( 1.0, span + s );
		if( !started )
			duration = std::max( 0.0, duration + s );
		break;
	case MODE_TO_TIME:
		targetOffset += s;
		value += s;
		span = std::max( 1.0, span + s );
		break;
	case MODE_STOPWATCH:
		value = std::max( 0.0, value + s );
		break;
	default:
		break;
	}
	previous = value;
}

/// How fast the counter should run (relative to real time) so that zero falls on a downbeat.
static double BeatRate( double remaining, float bpm, float barPhase )
{
	if( bpm < 20.0f || bpm > 400.0f || remaining <= 0.0 || remaining > 90.0 )
		return 1.0;
	double bar     = 240.0 / bpm;// 4/4 bar
	double toNext  = ( 1.0 - std::fmod( std::max( 0.0f, barPhase ), 1.0f ) ) * bar;
	double k       = std::round( ( remaining - toNext ) / bar );
	if( k < 0 )
		k = 0;
	double desired = toNext + k * bar;
	double err     = remaining - desired;// > 0: we are late, count faster
	// Stronger correction close to zero, never more than +-20% so seconds still feel like seconds.
	double gain = remaining < 8.0 ? 0.6 : 0.25;
	return 1.0 + std::clamp( err * gain, -0.2, 0.2 );
}

void Timer::Update( double dt, double nowEpoch, float bpm, float barPhase, bool zeroOnBeat )
{
	if( dt < 0 )
		dt = 0;
	previous = value;
	switch( mode )
	{
	case MODE_COUNTDOWN:
		if( running )
		{
			rate = zeroOnBeat ? BeatRate( value, bpm, barPhase ) : 1.0;
			value -= dt * rate;
		}
		break;
	case MODE_TO_TIME:
	{
		if( needTargetParse )
		{
			targetEpoch     = ParseTargetTime( targetText, nowEpoch );
			needTargetParse = false;
			if( targetEpoch > 0 )
				previous = value = span = targetEpoch + targetOffset - nowEpoch;
		}
		started = running = true;
		if( targetEpoch <= 0 )
		{
			value = previous = 0;
			break;
		}
		double wall = targetEpoch + targetOffset - nowEpoch;
		if( zeroOnBeat && wall > 0 && wall < 90 )
		{
			rate = BeatRate( value, bpm, barPhase );
			value -= dt * rate;
			value = std::clamp( value, wall - 1.5, wall + 1.5 );
		}
		else
		{
			rate  = 1.0;
			value = wall;
		}
		break;
	}
	case MODE_STOPWATCH:
		if( running )
			value += dt;
		break;
	case MODE_CLOCK:
	{
		time_t now = (time_t)nowEpoch;
		std::tm tm{};
#ifdef _WIN32
		localtime_s( &tm, &now );
#else
		localtime_r( &now, &tm );
#endif
		value = tm.tm_hour * 3600.0 + tm.tm_min * 60.0 + tm.tm_sec + ( nowEpoch - std::floor( nowEpoch ) );
		started = running = true;
		break;
	}
	default:
		break;
	}
}

}// namespace cda
