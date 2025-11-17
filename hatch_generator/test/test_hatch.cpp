#include <iostream>
#include <vector>
#include "HatchGenerator.h"

void testBasicHatch() {
    std::cout << "Testing basic hatch generation...\n";

    // Test circuit
    std::vector<Point2D> contour = {
        {0, 0}, {10, 0}, {10, 10}, {0, 10}
    };

    try {
        auto hatches = HatchGenerator::generateHatch(contour, 45, 1.0);
        std::cout << "? Generated " << hatches.size() << " hatch lines\n";

        // Simple visualization in the console
        auto svg = HatchGenerator::generateSVG(contour, hatches, "test_output.svg");
        std::cout << "? SVG generation successful\n";

    }
    catch (const std::exception& e) {
        std::cout << "? Error: " << e.what() << "\n";
    }
}

void testDifferentAngles() {
    std::cout << "\nTesting different angles...\n";

    std::vector<Point2D> contour = {
        {0, 0}, {10, 0}, {10, 10}, {0, 10}
    };

    std::vector<double> angles = { 0, 45, 90, 135 };

    for (double angle : angles) {
        try {
            auto hatches = HatchGenerator::generateHatch(contour, angle, 1.5);
            std::cout << "? Angle " << angle << "°: " << hatches.size() << " lines\n";
        }
        catch (const std::exception& e) {
            std::cout << "? Angle " << angle << "° failed: " << e.what() << "\n";
        }
    }
}

int main() {
    std::cout << "=== Hatch Generator Tests ===\n";

    testBasicHatch();
    testDifferentAngles();

    std::cout << "\n=== All tests completed ===\n";
    return 0;
}