/**
 * @file HatchGenerator.cpp
 * @brief Implementation of a hatch generator for the SLM slicer
 *
 * This file contains the implementation of algorithms for generating shading,
 * including geometric transformations and intersection processing.
 */

#include "HatchGenerator.h"
#include <algorithm>
#include <sstream>
#include <fstream>
#include <iostream>
#include <cmath>
#include <stdexcept>
#include <limits>

 /// The value of ? for mathematical calculations
const double PI = 3.14159265358979323846;
/// Precision of comparing floating point numbers
const double EPSILON = 1e-10;

bool HatchGenerator::validateContour(const std::vector<Point2D>& contour) {
    return contour.size() == 4;
}

void HatchGenerator::calculateBoundingBox(
    const std::vector<Point2D>& contour,
    Point2D& minPt,
    Point2D& maxPt
) {
    if (contour.empty()) return;

    minPt = contour[0];
    maxPt = contour[0];

    for (const auto& point : contour) {
        minPt.x = std::min(minPt.x, point.x);
        minPt.y = std::min(minPt.y, point.y);
        maxPt.x = std::max(maxPt.x, point.x);
        maxPt.y = std::max(maxPt.y, point.y);
    }
}

Point2D HatchGenerator::rotatePoint(const Point2D& point, double angle, const Point2D& center) {
    double rad = angle * PI / 180.0;
    double cosA = std::cos(rad);
    double sinA = std::sin(rad);

    double x = point.x - center.x;
    double y = point.y - center.y;

    double xRot = x * cosA - y * sinA;
    double yRot = x * sinA + y * cosA;

    return Point2D(xRot + center.x, yRot + center.y);
}

// A function for finding the intersection of two segments
bool lineSegmentIntersection(const Point2D& p1, const Point2D& p2,
    const Point2D& p3, const Point2D& p4,
    Point2D& result) {
    double x1 = p1.x, y1 = p1.y;
    double x2 = p2.x, y2 = p2.y;
    double x3 = p3.x, y3 = p3.y;
    double x4 = p4.x, y4 = p4.y;

    double denom = (x1 - x2) * (y3 - y4) - (y1 - y2) * (x3 - x4);
    if (std::abs(denom) < EPSILON) return false;

    double t = ((x1 - x3) * (y3 - y4) - (y1 - y3) * (x3 - x4)) / denom;
    double u = -((x1 - x2) * (y1 - y3) - (y1 - y2) * (x1 - x3)) / denom;

    // We use stricter checks with EPSILON
    if (t >= -EPSILON && t <= 1.0 + EPSILON && u >= -EPSILON && u <= 1.0 + EPSILON) {
        // If the intersection is very close to the borders, we adjust it
        t = std::max(0.0, std::min(1.0, t));
        u = std::max(0.0, std::min(1.0, u));

        result.x = x1 + t * (x2 - x1);
        result.y = y1 + t * (y2 - y1);
        return true;
    }

    return false;
}

std::vector<Line2D> HatchGenerator::generateHatch(
    const std::vector<Point2D>& contour,
    double angle,
    double step
) {
    if (!validateContour(contour)) {
        throw std::invalid_argument("Invalid contour: must be a rectangle with 4 points");
    }

    if (step <= 0) {
        throw std::invalid_argument("Step must be positive");
    }

    std::vector<Line2D> hatches;

    // Find bounding box
    Point2D bboxMin, bboxMax;
    calculateBoundingBox(contour, bboxMin, bboxMax);

    double width = bboxMax.x - bboxMin.x;
    double height = bboxMax.y - bboxMin.y;

    // Normalize the angle
    angle = std::fmod(angle, 180.0);
    if (angle < 0) angle += 180.0;

    std::cout << "DEBUG: Generating hatch for angle " << angle << "°, step " << step << std::endl;
    std::cout << "DEBUG: BBox: (" << bboxMin.x << "," << bboxMin.y << ") to ("
        << bboxMax.x << "," << bboxMax.y << ")" << std::endl;

    // Generate long lines and trim them along the outline
    double diagonal = std::sqrt(width * width + height * height);

    // We create lines that are guaranteed to cover the entire bounding box
    if (std::abs(angle) < EPSILON || std::abs(angle - 180.0) < EPSILON) {
        // Horizontal lines
        for (double y = bboxMin.y + step; y < bboxMax.y - EPSILON; y += step) {
            hatches.emplace_back(
                Point2D(bboxMin.x - width, y),  // We start to the left of the bbox
                Point2D(bboxMax.x + width, y)   // We finish to the right of the bbox
            );
        }
    }
    else if (std::abs(angle - 90.0) < EPSILON) {
        // Vertical lines
        for (double x = bboxMin.x + step; x < bboxMax.x - EPSILON; x += step) {
            hatches.emplace_back(
                Point2D(x, bboxMin.y - height),  // We start from the bottom of the bbox
                Point2D(x, bboxMax.y + height)   // We finish from the top of the bbox
            );
        }
    }
    else {
        // Diagonal lines
        double rad = angle * PI / 180.0;
        double cosA = std::cos(rad);
        double sinA = std::sin(rad);

        // We calculate the distance between lines in a direction perpendicular to the angle
        double normalAngle = angle + 90.0;
        double normalRad = normalAngle * PI / 180.0;
        Point2D normal(std::cos(normalRad), std::sin(normalRad));

        // Projections of the bounding box corners onto the normal
        std::vector<double> projections;
        projections.push_back(bboxMin.x * normal.x + bboxMin.y * normal.y);
        projections.push_back(bboxMin.x * normal.x + bboxMax.y * normal.y);
        projections.push_back(bboxMax.x * normal.x + bboxMin.y * normal.y);
        projections.push_back(bboxMax.x * normal.x + bboxMax.y * normal.y);

        double minProj = *std::min_element(projections.begin(), projections.end());
        double maxProj = *std::max_element(projections.begin(), projections.end());

        std::cout << "DEBUG: minProj=" << minProj << ", maxProj=" << maxProj << std::endl;

        // start with minProj (including the boundary line)
        // and use a smaller step for numerical stability
        int numLines = std::ceil((maxProj - minProj) / step);

        for (int i = 0; i <= numLines; ++i) {
            double d = minProj + i * step;

            // Skip if you go beyond the limits (with a small margin)
            if (d > maxProj + EPSILON) continue;

            // Calculate a point on the line - use the center of the bounding box as a reference point
            Point2D center((bboxMin.x + bboxMax.x) / 2, (bboxMin.y + bboxMax.y) / 2);
            Point2D pointOnLine;

            // We find a point on the line that passes through the center
            if (std::abs(normal.x) > EPSILON) {
                pointOnLine.x = (d - center.y * normal.y) / normal.x;
                pointOnLine.y = center.y;
            }
            else {
                pointOnLine.x = center.x;
                pointOnLine.y = (d - center.x * normal.x) / normal.y;
            }

            // Create a long line at an angle through this point
            Point2D start, end;

            // The line should be long enough to cross the bounding box
            double lineLength = diagonal * 2;

            start.x = pointOnLine.x - lineLength * cosA;
            start.y = pointOnLine.y - lineLength * sinA;

            end.x = pointOnLine.x + lineLength * cosA;
            end.y = pointOnLine.y + lineLength * sinA;

            hatches.emplace_back(start, end);

            std::cout << "DEBUG: Line " << i << " at d=" << d << " from (" << start.x << "," << start.y
                << ") to (" << end.x << "," << end.y << ")" << std::endl;
        }
    }

    std::cout << "DEBUG: Generated " << hatches.size() << " raw lines" << std::endl;

    // Now we cut the lines along the rectangle outline
    std::vector<Line2D> clippedHatches;

    for (const auto& hatch : hatches) {
        std::vector<Point2D> intersections;

        // We find intersections with all sides of the rectangle
        for (size_t i = 0; i < contour.size(); ++i) {
            Point2D p1 = contour[i];
            Point2D p2 = contour[(i + 1) % contour.size()];
            Point2D intersection;

            if (lineSegmentIntersection(hatch.start, hatch.end, p1, p2, intersection)) {
                // Check if there is already an intersection point (avoid duplicates)
                bool duplicate = false;
                for (const auto& existing : intersections) {
                    if (std::abs(existing.x - intersection.x) < EPSILON &&
                        std::abs(existing.y - intersection.y) < EPSILON) {
                        duplicate = true;
                        break;
                    }
                }
                if (!duplicate) {
                    intersections.push_back(intersection);
                }
            }
        }

        // If we find 2 intersections, we create a cropped line
        if (intersections.size() == 2) {
            clippedHatches.emplace_back(intersections[0], intersections[1]);
        }
        else if (intersections.size() > 2) {
            // A rectangle should have a maximum of 2 intersections.
            // but if there are more, sort by distance from the beginning of the line
            std::sort(intersections.begin(), intersections.end(),
                [&hatch](const Point2D& a, const Point2D& b) {
                    double distA = std::hypot(a.x - hatch.start.x, a.y - hatch.start.y);
                    double distB = std::hypot(b.x - hatch.start.x, b.y - hatch.start.y);
                    return distA < distB;
                });

            // We take the first and last points
            clippedHatches.emplace_back(intersections[0], intersections.back());
        }
        // if only 1 intersection is found, it may be a corner touch
        // In this case, we skip the line (it is degenerate into a point)
    }

    std::cout << "DEBUG: After clipping: " << clippedHatches.size() << " lines" << std::endl;

    return clippedHatches;
}

std::string HatchGenerator::generateSVG(
    const std::vector<Point2D>& contour,
    const std::vector<Line2D>& hatches,
    const std::string& filename
) {
    std::stringstream svg;

    Point2D minPt, maxPt;
    calculateBoundingBox(contour, minPt, maxPt);

    double padding = 2;
    double width = maxPt.x - minPt.x + 2 * padding;
    double height = maxPt.y - minPt.y + 2 * padding;

    svg << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    svg << "<svg width=\"" << width << "\" height=\"" << height
        << "\" viewBox=\"" << (minPt.x - padding) << " " << (minPt.y - padding)
        << " " << width << " " << height << "\" xmlns=\"http://www.w3.org/2000/svg\">\n";

    // Background
    svg << "  <rect x=\"" << (minPt.x - padding) << "\" y=\"" << (minPt.y - padding)
        << "\" width=\"" << width << "\" height=\"" << height
        << "\" fill=\"white\"/>\n";

    // Contour
    svg << "  <polygon points=\"";
    for (const auto& point : contour) {
        svg << point.x << "," << point.y << " ";
    }
    svg << "\" fill=\"none\" stroke=\"blue\" stroke-width=\"0.2\"/>\n";

    // Hatching lines
    for (size_t i = 0; i < hatches.size(); ++i) {
        const auto& line = hatches[i];
        svg << "  <line x1=\"" << line.start.x << "\" y1=\"" << line.start.y
            << "\" x2=\"" << line.end.x << "\" y2=\"" << line.end.y
            << "\" stroke=\"red\" stroke-width=\"0.1\"/>\n";
    }

    svg << "</svg>";

    std::string result = svg.str();

    if (!filename.empty()) {
        std::ofstream file(filename);
        if (file) {
            file << result;
            std::cout << "SVG saved to: " << filename << std::endl;
        }
        else {
            std::cerr << "ERROR: Could not open file " << filename << " for writing" << std::endl;
        }
    }

    return result;
}