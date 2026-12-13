#include "Profiler.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

long long square(int x) {
    enterFunction(__func__);
    const long long result = 1LL * x * x;
    exitFunction();
    return result;
}

long long cube(int x) {
    enterFunction(__func__);
    const long long result = 1LL * x * x * x;
    exitFunction();
    return result;
}

long long f1(int repeats) {
    enterFunction(__func__);
    long long sum = 0;
    for (int i = 1; i <= repeats; ++i) {
        sum += square(i);
        sum += cube(i);
    }
    exitFunction();
    return sum;
}

long long f2(int repeats) {
    enterFunction(__func__);
    long long sum = 0;
    for (int i = 1; i <= repeats; ++i) {
        sum += square(i);
        sum += cube(i);
        sum += cube(i);
    }
    exitFunction();
    return sum;
}

int main() {
    std::cout << "Working folder: " << std::filesystem::current_path() << '\n';
    std::ifstream input("input.txt");
    int pairs, extraSquares, rounds, skip, repeats;
    std::string extra;
    if (!(input >> pairs >> extraSquares >> rounds >> skip >> repeats) ||
        (input >> extra) || pairs < 0 || pairs > 1000 || extraSquares < 0 ||
        extraSquares > 1000 || rounds < 0 || rounds > 1000 || skip < 0 ||
        skip > 1000 || repeats < 1 || repeats > 100) {
        std::cerr << "Check input.txt. Use five integers, e.g. 99 49 49 6 5.\n"
                  << "First four: 0 to 1000. Last: 1 to 100.\n";
        return 1;
    }

    // Measure the workload, excluding input and output.
    enterFunction(__func__);
    long long checksum = 0;
    for (int i = 1; i <= pairs; ++i) {
        checksum += square(i);
        checksum += cube(i);
    }
    for (int i = 1; i <= extraSquares; ++i) checksum += square(i);
    for (int j = 1; j <= rounds; ++j) {
        checksum += f1(repeats);
        if (j > skip) checksum += f2(repeats);
    }
    exitFunction();

    try {
        saveProfile();
    } catch (const std::ios_base::failure& error) {
        std::cerr << "Could not write output files: " << error.what() << '\n';
        return 2;
    }
    std::cout << "Checksum: " << checksum << "\nSaved path_profiles.txt, event_log.txt, "
              << "call_counts.txt and timings.txt\n";
}
