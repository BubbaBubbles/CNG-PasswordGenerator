#include "PasswordGenerator.h"

#include <functional>
#include <iostream>
#include <locale>
#include <sstream>
#include <string>
#include <windows.h>



// A custom numpunct facet that explicitly enforces US comma grouping
struct us_punct : std::numpunct<char> {
	char do_thousands_sep() const override { return ','; }
	std::string do_grouping() const override { return "\3"; }
};

void PrintFormattedResults(
	long long totalIterations,
	double durationMs,
	const std::string& finalPassword,
	const bool& success
) {
	// Create a custom locale using comma punctuation rule
	std::locale usLocale(std::cout.getloc(), new us_punct);

	// Apply the locale temporarily to std::cout
	std::cout.imbue(usLocale);

	std::cout << "\n--- Generation Complete ---\n";
	// Any integer streamed out will automatically include commas
	std::cout << "Total combined attempts: " << totalIterations << "\n";
	std::cout << "Time elapsed: " << durationMs << " ms (" << (durationMs / 1000.0) << " seconds)\n";
	if (success) {
		std::cout << "Password:\n" << finalPassword << "\n";
	}
	else {
		std::cout << "Generation was terminated or failed.\n";
	}
}

// Reusable helper function for integer input
int PromptForInteger(const std::string& prompt, int defaultValue, std::function<bool(int)> isValid) {
	std::string inputLine;

	std::cout << prompt << " [Default: " << defaultValue << "]: ";
	std::getline(std::cin, inputLine);

	if (inputLine.empty()) {
		std::cout << "Using default: " << defaultValue << "\n";
		return defaultValue;
	}

	std::stringstream ss(inputLine);
	int value;
	if ((ss >> value) && isValid(value)) {
		return value;
	}

	std::cout << "Invalid input. Defaulting to: " << defaultValue << "\n";
	return defaultValue;
}

// Windows Console Control Handler callback
BOOL WINAPI ConsoleHandler(DWORD signal) {
	if (signal == CTRL_C_EVENT) {
		std::cout << "\n[Ctrl+C intercepted! Shutting down threads gracefully...]\n";
		// Trigger the atomic flag so all worker threads stop their loops
		foundMatch.store(true, std::memory_order_relaxed);
		return TRUE;
	}
	return FALSE;
}

int main() {
	if (!SetConsoleCtrlHandler(ConsoleHandler, TRUE)) {
		std::cerr << "Warning: Could not set control handler.\n";
	}

	int passwordLength = PromptForInteger(
		"Input Password Length (20-256 Characters)",
		32,
		[](int val) { return val >= 20 && val <= 256; }
	);

	int complexity = PromptForInteger(
		"Input Password Complexity",
		3,
		[](int val) { return val >= 1; }
	);

	if (complexity * 4 > passwordLength) {
		std::cerr << "Error: Complexity requirements exceed password length.\n";
		return 1;
	}

	std::string finalPassword;
	long long elapsedMSeconds;
	long long totalAttempts;
	bool success = GetComplexPasswordParallel(
		passwordLength,
		complexity,
		finalPassword,
		elapsedMSeconds,
		totalAttempts
	);

	PrintFormattedResults(totalAttempts, elapsedMSeconds, finalPassword, success);

	// --- Prevent Auto-Close ---
	std::cout << "\nPress Enter to exit...";
	std::string dummy;
	std::getline(std::cin, dummy);

	return 0;
}