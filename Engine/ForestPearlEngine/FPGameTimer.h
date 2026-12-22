//***************************************************************************************
// GameTimer.h by Frank Luna (C) 2011 All Rights Reserved.
//***************************************************************************************

#ifndef GAMETIMER_H
#define GAMETIMER_H
#include "FPGameInstanceSubSystem.h"

class FPGameTimer : public FPGameInstanceSubSystem
{
public:
	FPGameTimer();

	float TotalTime()const; // in seconds
	float DeltaTime()const; // in seconds

	float DeltaTimeMS()const; // in mili-seconds, 추가

	void Reset(); // Call before message loop.
	void Start(); // Call when unpaused.
	void Stop();  // Call when paused.
	bool IsStopped() const { return mStopped; }
	void Tick();  // Call every frame.

private:
	double mSecondsPerCount;
	double mDeltaTime;

	__int64 mBaseTime;
	__int64 mPausedTime;
	__int64 mStopTime;
	__int64 mPrevTime;
	__int64 mCurrTime;

	bool mStopped = false;;
};

#endif // GAMETIMER_H