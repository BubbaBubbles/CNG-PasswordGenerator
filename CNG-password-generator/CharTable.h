#pragma once
#include <array>
#include <cstdint>
#include <string_view>

// Pre-computed lookup tables for O(1) character classification (0-255 ASCII/Byte values)
enum CharType : uint8_t {
	None = 0,
	Lower = 1,
	Upper = 2,
	Digit = 4,
	Special = 8
};


// Global or static lookup table initialized once
// Helper function to initialize the lookup table cleanly
// Inline/constexpr allows this to be defined in a header without linker duplication errors
constexpr auto InitializeCharTable() {
	std::array<uint8_t, 256> table = { 0 };
	for (int c = 'a'; c <= 'z'; ++c) table[c] = Lower;
	for (int c = 'A'; c <= 'Z'; ++c) table[c] = Upper;
	for (int c = '0'; c <= '9'; ++c) table[c] = Digit;
	constexpr std::string_view specials = "!@#$%^&*()_=+[]{}:;<>,.?/~`-";
	for (char c : specials) {
		table[static_cast<unsigned char>(c)] = Special;
	}
	return table;
}

// Instantiated once at compile-time/startup safely
const auto CharTable = InitializeCharTable();