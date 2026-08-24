#pragma once
#include <atomic>
#include <string>

extern std::atomic<bool> foundMatch;

// Declares the high-level function that runs the multi-threaded search
bool GetComplexPasswordParallel(
	int passwordLength,
	int complexity,
	std::string& outPassword,
	long long& outElapsedMSeconds,
	long long& outTotalAttempts
);