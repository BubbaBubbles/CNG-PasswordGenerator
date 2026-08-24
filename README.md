# High-Performance Parallel Password Generator

A multithreaded, high-performance secure password generator written in C++, utilizing Windows hardware random generation and optimized character lookup tables for maximum speed.

## Features
- **Multi-threaded Execution:** Automatically uses all available power from your CPU.
- **Hardware-Backed Randomness:** Uses secure operating system features to generate truly random numbers.
- **Graceful Shutdown:** Press `Ctrl+C` at any time to safely stop the generation process.

---

## What is the "Complexity" Parameter?

The **Complexity** parameter simply sets the minimum number of each character type required in your password. It ensures your password includes a balanced mix of:

- **Lowercase letters** (e.g., `a-z`)
- **Uppercase letters** (e.g., `A-Z`)
- **Digits** (e.g., `0-9`)
- **Special characters** (e.g., `!@#$%^&*`)

For example, if you set a complexity requirement, the generator's multi-threaded engine will rapidly test combinations until it finds a password that contains at least that many of each required character type.

---

## License
This project is licensed under a custom source-available license. See the [LICENSE](LICENSE) file for details.
- **Free for non-commercial/personal use** with required attribution.
- **Commercial use** is strictly prohibited without explicit prior written permission from the author.