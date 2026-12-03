#pragma once
#include <ctime>
#include <string>

namespace cda
{
enum Mode
{
	MODE_COUNTDOWN = 0,// a duration (h:m:s)
	MODE_TO_TIME,      // until a wall-clock time ("19:30" or "2026-12-31 23:59")
	MODE_STOPWATCH,    // counts up from 0
	MODE_CLOCK,        // shows the current time
	MODE_COUNT
};

enum AfterZero
{
	AFTER_OVERTIME = 0,// "+0:12"
	AFTER_HOLD,        // stays at 0:00
	AFTER_DISAPPEAR,   // everything fades out
	AFTER_LOOP,        // starts again
	AFTER_COUNT
};

enum Format
{
	FMT_AUTO = 0,// 1:02:03 / 4:05 / 3d 01:02:03
	FMT_HMS,     // 0:04:05
	FMT_MS,      // 04:05 (minutes may exceed 59)
	FMT_S,       // 245
	FMT_MS_TENTHS,// 4:05.3
	FMT_DAYS,    // 0d 00:04:05
	FMT_COUNT
};

/// Formats a number of whole (or tenth) seconds for display.
std::string FormatSeconds( double seconds, int format, bool leadingZero, bool roundUp );

/// Parses "90", "1:30", "1:02:03" into seconds. Returns -1 when invalid/empty.
double ParseDuration( const std::string& text );

/// Parses a target time: "19:30", "19:30:15", "2026-12-31 23:59", "31/12/2026 23:59:59".
/// Returns the absolute time (seconds since epoch, local time) of the next occurrence
/// (times without a date roll over to tomorrow when already past), or -1 when invalid.
double ParseTargetTime( const std::string& text, double nowEpoch );

/// The counter. Pure logic, driven by Update( dt ): no clocks inside, so it can be unit tested.
class Timer
{
public:
	void SetMode( int mode );
	void SetDuration( double seconds );// applied immediately when the counter has not started yet
	void SetTarget( const std::string& text );
	void SetAutoStart( bool v ) { autoStart = v; }

	void Restart();
	void StartPause();
	void Start();// runs (no-op in "to time" / clock, which always run)
	void AddSeconds( double s );

	/// dt: real seconds since the previous frame. nowEpoch: wall-clock seconds (local).
	/// bpm/barPhase from the host; zeroOnBeat bends the pace so zero lands on a downbeat.
	void Update( double dt, double nowEpoch, float bpm, float barPhase, bool zeroOnBeat );

	int GetMode() const { return mode; }
	bool IsRunning() const { return running; }
	bool HasStarted() const { return started; }
	bool CountsDown() const { return mode == MODE_COUNTDOWN || mode == MODE_TO_TIME; }
	/// Countdown / To time: seconds left (negative after zero). Stopwatch: elapsed.
	double Value() const { return value; }
	double PreviousValue() const { return previous; }
	double Rate() const { return rate; }
	double Duration() const { return duration; }
	/// Total length of the current count (for progress bars): the duration, or for "to time" the
	/// time that was left when the target was set. 0 when not applicable.
	double Span() const { return span; }
	bool TargetValid() const { return targetEpoch > 0; }

private:
	int mode          = MODE_COUNTDOWN;
	double duration   = 300.0;
	double value      = 300.0;
	double previous   = 300.0;
	double rate       = 1.0;
	double span       = 300.0;
	bool running      = false;
	bool started      = false;
	bool autoStart    = true;
	std::string targetText;
	double targetEpoch = -1.0;
	double targetOffset = 0.0;// +/- minutes added in "to time" mode
	bool needTargetParse = true;
};

}// namespace cda
