/**
 * @file main.cpp
 * @brief The main executable file of the hatching generator
 *
 * This file contains the program's entry point and command-line argument processing
 * to generate shading with the specified parameters.
 */

#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include "HatchGenerator.h"

 /**
  * @brief Displays help on using the program
  */
void printUsage() {
    std::cout << "Usage: hatch_generator --angle <angle> --step <step> [--svg <filename>]\n";
    std::cout << "Options:\n";
    std::cout << "  --angle <degrees>   Hatch angle (0-180)\n";
    std::cout << "  --step <distance>   Distance between hatch lines\n";
    std::cout << "  --svg <filename>    Generate SVG visualization\n";
    std::cout << "  --help              Show this help\n";
}

/**
 * @brief The main function of the program
 * @param argc Number of command line arguments
 * @param argv Array of command line arguments
 * @return Program exit code (0 - success, 1 - error)
 */
int main(int argc, char* argv[]) {
    // Default settings
    double angle = 45.0;
    double step = 1.0;
    std::string svgFilename;

    // Command Line argument parsing
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        if (arg == "--angle" && i + 1 < argc) {
            angle = std::stod(argv[++i]);
        }
        else if (arg == "--step" && i + 1 < argc) {
            step = std::stod(argv[++i]);
        }
        else if (arg == "--svg" && i + 1 < argc) {
            svgFilename = argv[++i];
        }
        else if (arg == "--help") {
            printUsage();
            return 0;
        }
    }

    try {
        // The test contour of the square 10x10
        std::vector<Point2D> contour = {
            {0, 0}, {10, 0}, {10, 10}, {0, 10}
        };

        // Hatching generation
        auto hatches = HatchGenerator::generateHatch(contour, angle, step);

        // Text output
        std::cout << "Generated " << hatches.size() << " hatch lines:\n";
        for (size_t i = 0; i < hatches.size(); ++i) {
            const auto& line = hatches[i];
            std::cout << "Line " << (i + 1) << ": ("
                << line.start.x << "," << line.start.y << ") -> ("
                << line.end.x << "," << line.end.y << ")\n";
        }

        // SVG visualization (optional)
        if (!svgFilename.empty()) {
            auto svg = HatchGenerator::generateSVG(contour, hatches, svgFilename);
            std::cout << "SVG visualization saved to: " << svgFilename << "\n";
        }

    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}