#include <iostream>
#include <vector>
#include <iomanip>
#include "HatchGenerator.h"

void debugHatchGeneration() {
    std::cout << "=== Debug Hatch Generation ===\n";

    std::vector<Point2D> contour = {
        {0, 0}, {10, 0}, {10, 10}, {0, 10}
    };

    std::vector<double> angles = { 0, 45, 90, 135 };
    double step = 1.0;

    for (double angle : angles) {
        std::cout << "\n--- Angle: " << angle << "° ---\n";

        try {
            auto hatches = HatchGenerator::generateHatch(contour, angle, step);
            std::cout << "Generated " << hatches.size() << " lines:\n";

            for (size_t i = 0; i < std::min(hatches.size(), size_t(3)); ++i) {
                const auto& line = hatches[i];
                std::cout << "  Line " << (i + 1) << ": ("
                    << std::fixed << std::setprecision(2)
                    << line.start.x << "," << line.start.y << ") -> ("
                    << line.end.x << "," << line.end.y << ")\n";
            }
            if (hatches.size() > 3) {
                std::cout << "  ... and " << (hatches.size() - 3) << " more lines\n";
            }

        }
        catch (const std::exception& e) {
            std::cout << "ERROR: " << e.what() << "\n";
        }
    }
}

void testBoundingBox() {
    std::cout << "\n=== Testing Bounding Box ===\n";

    std::vector<Point2D> contour = {
        {0, 0}, {10, 0}, {10, 10}, {0, 10}
    };

    Point2D minPt, maxPt;
    HatchGenerator::calculateBoundingBox(contour, minPt, maxPt);

    std::cout << "BBox Min: (" << minPt.x << ", " << minPt.y << ")\n";
    std::cout << "BBox Max: (" << maxPt.x << ", " << maxPt.y << ")\n";
    std::cout << "Width: " << (maxPt.x - minPt.x) << ", Height: " << (maxPt.y - minPt.y) << "\n";
}

int main() {
    testBoundingBox();
    debugHatchGeneration();
    return 0;
}