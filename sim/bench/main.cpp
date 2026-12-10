// Bench: command-line runner without a window.
// For now it only shows that the build works. Reading an experiment
// config and writing the CSV come with issue #14.
#include <iostream>

int main(int argc, char** argv) {
    std::cout << "bench: warehouse simulator runner (skeleton)\n";
    if (argc > 1) {
        std::cout << "config given: " << argv[1] << "\n";
    }
    return 0;
}
