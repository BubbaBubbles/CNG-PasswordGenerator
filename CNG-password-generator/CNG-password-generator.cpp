#include <iostream>
#include <string>
#include <vector>
#include <regex>
#include <windows.h>
#include <bcrypt.h>

// Link against the CNG library
#pragma comment(lib, "bcrypt.lib")

// Function to check complexity constraints
bool CheckComplexity(const std::string& password, int complexity) {
    // Equivalent to PowerShell's -creplace regex checks
    std::regex lower("[a-z]");
    std::regex upper("[A-Z]");
    std::regex digit("[0-9]");
    std::regex special(R"([!@#\$%\^&\*\(\)_\+=\[\]\{\}:;<>\.,\?/~`-])");

    auto count_matches = [](const std::string& str, const std::regex& reg) {
        auto begin = std::sregex_iterator(str.begin(), str.end(), reg);
        auto end = std::sregex_iterator();
        return std::distance(begin, end);
        };

    return (count_matches(password, lower) >= complexity) &&
        (count_matches(password, upper) >= complexity) &&
        (count_matches(password, digit) >= complexity) &&
        (count_matches(password, special) >= complexity);
}

void GetComplexPasswordSecure(int passwordLength, int complexity) {
    const std::string chars =
        "abcdefghijklmnopqrstuvwxyz"
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "0123456789"
        "!@#$%^&*()_=+[]{}:;<>,.?/~`-";

    std::string generatedPassword;
    long long iterations = 0;
    std::vector<unsigned char> randomBytes(passwordLength);

    do {
        // Generate cryptographically secure random bytes via Windows CNG
        NTSTATUS status = BCryptGenRandom(
            NULL,
            randomBytes.data(),
            static_cast<ULONG>(randomBytes.size()),
            BCRYPT_USE_SYSTEM_PREFERRED_RNG
        );

        if (!BCRYPT_SUCCESS(status)) {
            std::cerr << "Error generating secure random bytes: " << status << "\n";
            return;
        }

        generatedPassword.clear();
        generatedPassword.reserve(passwordLength);

        // Map the secure random bytes to your character set safely
        for (int i = 0; i < passwordLength; ++i) {
            // Use modulo mapping (or rejection sampling for absolute uniformity)
            size_t index = randomBytes[i] % chars.size();
            generatedPassword += chars[index];
        }

        iterations++;
    } while (!CheckComplexity(generatedPassword, complexity)); // Assumes CheckComplexity is defined

    std::cout << "\nGeneration attempts: " << iterations << "\n";
    std::cout << "Password: " << generatedPassword << "\n";
}

int main() {
    int passwordLength = 0;
    int complexity = 20;

    // Basic input handling
    std::cout << "Input Password Length (20-128 Characters): ";
    if (!(std::cin >> passwordLength) || passwordLength < 20 || passwordLength > 128) {
        std::cout << "Invalid length. Defaulting to 32 characters.\n";
        passwordLength = 32;
    }

    if (complexity * 4 > passwordLength) {
        std::cerr << "Error: Complexity requirements exceed password length.\n";
        return 1;
    }

    GetComplexPasswordSecure(passwordLength, complexity);

    return 0;
}