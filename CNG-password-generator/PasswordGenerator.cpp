#pragma comment(lib, "bcrypt.lib")

#include "CharTable.h"
#include "PasswordGenerator.h"

#include <Windows.h>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <functional>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

std::atomic<bool> foundMatch{ false };

static void WorkerTask(
	int passwordLength,
	int complexity,
	const std::string& chars,
	std::string& outPassword,
	long long& outIterations
) {
	long long localIterations = 0;

	//64 KB Local Random Buffer
	const size_t bufferSize = 65536;
	std::vector<unsigned char> randomBuffer(bufferSize);
	size_t byteIndex = bufferSize;

	// Stack-allocated buffer for the candidate password (max length 256, based on validation)
	char candidate[256];

	while (!foundMatch.load(std::memory_order_relaxed)) {
		if (byteIndex + passwordLength > bufferSize) {
			NTSTATUS status = BCryptGenRandom(
				NULL,
				randomBuffer.data(),
				static_cast<ULONG>(bufferSize),
				BCRYPT_USE_SYSTEM_PREFERRED_RNG
			);
			if (!BCRYPT_SUCCESS(status)) break;
			byteIndex = 0;
		}
		int lowerCount = 0;
		int upperCount = 0;
		int digitCount = 0;
		int specialCount = 0;

		// Generate and validate simultaneously in a single pass
		for (int i = 0; i < passwordLength; ++i) {
			unsigned char randByte = randomBuffer[byteIndex++];
			char selectedChar = chars[randByte % chars.size()];
			candidate[i] = selectedChar;

			// O(1) Lookup instead of function calls or string searches
			uint8_t type = CharTable[static_cast<unsigned char>(selectedChar)];
			if (type & Lower) lowerCount++;
			else if (type & Upper) upperCount++;
			else if (type & Digit) digitCount++;
			else if (type & Special) specialCount++;
		}

		localIterations++;

		// Fast-fail check: If any category is already below complexity, discard immediately
		if (lowerCount >= complexity && upperCount >= complexity &&
			digitCount >= complexity && specialCount >= complexity) {

			bool expected = false;
			if (foundMatch.compare_exchange_strong(expected, true)) {
				outPassword = std::string(candidate, passwordLength);
			}
			break;
		}
	}

	outIterations = localIterations;
}

bool GetComplexPasswordParallel(
	int passwordLength,
	int complexity,
	std::string& outPassword,
	long long& outElapsedMSeconds,
	long long& outTotalAttempts
) {
	foundMatch.store(false);

	const std::string chars =
		"abcdefghijklmnopqrstuvwxyz"
		"ABCDEFGHIJKLMNOPQRSTUVWXYZ"
		"0123456789"
		"!@#$%^&*()_=+[]{}:;<>,.?/~`-";

	unsigned int numThreads = std::thread::hardware_concurrency();
	if (numThreads == 0) numThreads = 4;
	if (static_cast<double>(passwordLength) / (complexity * 4) >= 1.1 || complexity <= 20) numThreads = 4;
	if (complexity <= 6) numThreads = 1;
	std::cout << "Spawning " << numThreads << " parallel threads for password generation...\n";

	std::vector<std::string> results(numThreads);
	std::vector<long long> iterations(numThreads);
	std::vector<std::jthread> threads;

	auto startTime = std::chrono::high_resolution_clock::now();

	for (unsigned int i = 0; i < numThreads; ++i) {
		threads.emplace_back(
			WorkerTask,
			passwordLength,
			complexity,
			std::cref(chars),
			std::ref(results[i]),
			std::ref(iterations[i])

		);
	}

	threads.clear();

	auto endTime = std::chrono::high_resolution_clock::now();

	outElapsedMSeconds = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();

	bool success = false;
	outTotalAttempts = 0;
	for (unsigned int i = 0; i < numThreads; ++i) {
		outTotalAttempts += iterations[i];
		if (!results[i].empty()) {
			outPassword = results[i];
			success = true;
		}
	}

	return success;
}