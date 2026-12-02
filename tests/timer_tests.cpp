// Unit tests for the counter logic (no OpenGL).
#include "Timer.h"
#include <cmath>
#include <cstdio>
#include <ctime>

using namespace cda;

static int failures = 0;
#define CHECK( cond )                                                           \
	do                                                                          \
	{                                                                           \
		if( !( cond ) )                                                         \
		{                                                                       \
			std::printf( "FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond );       \
			++failures;                                                         \
		}                                                                       \
	} while( 0 )

int main()
{
	// formatting
	CHECK( FormatSeconds( 300, FMT_AUTO, false, true ) == "5:00" );
	CHECK( FormatSeconds( 299.2, FMT_AUTO, false, true ) == "5:00" );
	CHECK( FormatSeconds( 298.9, FMT_AUTO, false, true ) == "4:59" );
	CHECK( FormatSeconds( 0.01, FMT_AUTO, false, true ) == "0:01" );
	CHECK( FormatSeconds( 0, FMT_AUTO, false, true ) == "0:00" );
	CHECK( FormatSeconds( 3725, FMT_AUTO, false, true ) == "1:02:05" );
	CHECK( FormatSeconds( 3725, FMT_MS, true, true ) == "62:05" );
	CHECK( FormatSeconds( 65, FMT_AUTO, true, true ) == "01:05" );
	CHECK( FormatSeconds( 65, FMT_S, false, true ) == "65" );
	CHECK( FormatSeconds( 9.25, FMT_MS_TENTHS, false, true ) == "0:09.3" );
	CHECK( FormatSeconds( 90061, FMT_AUTO, false, true ) == "1d 01:01:01" );
	CHECK( FormatSeconds( 12.7, FMT_AUTO, false, false ) == "0:12" );

	// parsing
	CHECK( ParseDuration( "1:00" ) == 60 );
	CHECK( ParseDuration( "30" ) == 30 );
	CHECK( ParseDuration( "1:02:03" ) == 3723 );
	CHECK( ParseDuration( "" ) < 0 );
	CHECK( ParseDuration( "abc" ) < 0 );

	std::tm tm{};
	tm.tm_year  = 2026 - 1900, tm.tm_mon = 11, tm.tm_mday = 2, tm.tm_hour = 19, tm.tm_min = 0, tm.tm_isdst = -1;
	double now  = (double)std::mktime( &tm );
	CHECK( std::fabs( ParseTargetTime( "19:30", now ) - ( now + 1800 ) ) < 1 );
	CHECK( std::fabs( ParseTargetTime( "18:00", now ) - ( now + 23 * 3600 ) ) < 3700 );// tomorrow (DST tolerant)
	CHECK( std::fabs( ParseTargetTime( "2026-12-02 20:00", now ) - ( now + 3600 ) ) < 1 );
	CHECK( std::fabs( ParseTargetTime( "02/12/2026 20:00:30", now ) - ( now + 3630 ) ) < 1 );
	CHECK( ParseTargetTime( "hello", now ) < 0 );

	// countdown
	Timer t;
	t.SetDuration( 10 );
	t.Restart();
	CHECK( t.IsRunning() );
	for( int i = 0; i < 30; ++i )
		t.Update( 0.1, now, 0, 0, false );
	CHECK( std::fabs( t.Value() - 7.0 ) < 1e-6 );
	t.StartPause();
	t.Update( 5, now, 0, 0, false );
	CHECK( std::fabs( t.Value() - 7.0 ) < 1e-6 );
	t.StartPause();
	t.AddSeconds( 60 );
	CHECK( std::fabs( t.Value() - 67.0 ) < 1e-6 );
	t.SetDuration( 20 );// +10 s while running
	CHECK( std::fabs( t.Value() - 77.0 ) < 1e-6 );
	t.Update( 80, now, 0, 0, false );
	CHECK( t.Value() < 0 );// overtime

	// no auto start
	Timer t2;
	t2.SetAutoStart( false );
	t2.SetDuration( 5 );
	t2.Restart();
	t2.Update( 1, now, 0, 0, false );
	CHECK( t2.Value() == 5 );
	t2.SetDuration( 8 );
	CHECK( t2.Value() == 8 );

	// zero on beat: 120 bpm -> 2 s bars, with the host's downbeats at several offsets.
	for( double offset : { 0.3, 0.9, 1.1, 1.7 } )
	{
		Timer b;
		b.SetDuration( 20.0 );
		b.Restart();
		double host = 0, dt = 1.0 / 60.0;
		double zeroAt = -1;
		while( b.Value() > 0 && host < 40 )
		{
			float phase = (float)std::fmod( ( host - offset ) / 2.0 + 10.0, 1.0 );
			b.Update( dt, now, 120.0f, phase, true );
			host += dt;
			if( b.Value() <= 0 )
				zeroAt = host;
		}
		double off = std::fmod( zeroAt - offset + 100.0, 2.0 );
		off        = std::min( off, 2.0 - off );
		std::printf( "zero on beat (downbeats at %.1f + 2k s): zero at %.3f s, %.3f s from a downbeat\n", offset, zeroAt, off );
		CHECK( off < 0.05 );
	}

	// stopwatch
	Timer s;
	s.SetMode( MODE_STOPWATCH );
	s.Restart();
	s.Update( 3.5, now, 0, 0, false );
	CHECK( std::fabs( s.Value() - 3.5 ) < 1e-9 );

	// to time
	Timer tt;
	tt.SetMode( MODE_TO_TIME );
	tt.SetTarget( "19:30" );
	tt.Restart();
	tt.Update( 0.016, now, 0, 0, false );
	CHECK( std::fabs( tt.Value() - 1800 ) < 1 );
	tt.AddSeconds( 60 );
	tt.Update( 0.016, now + 1, 0, 0, false );
	CHECK( std::fabs( tt.Value() - 1859 ) < 1 );

	std::printf( failures ? "%d FAILURES\n" : "all timer tests passed\n", failures );
	return failures ? 1 : 0;
}
