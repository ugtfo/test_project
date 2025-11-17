#pragma once

#include <vector>
#include <cmath>
#include <string>
#include <stdexcept>

/**
 * @brief 2D a point with x and y coordinates
 */
struct Point2D {
    double x, y;
    /**
     * @brief The Point Constructor
     * @param The X coordinate
     * @param The Y coordinate
     */
    Point2D(double x = 0, double y = 0) : x(x), y(y) {}
};

/**
 * @brief 2D a line with start and end points
 */
struct Line2D {
    Point2D start, end;
    /**
     * @brief Line Constructor
     * @param s The starting point
     * @param e The end point
     */
    Line2D(const Point2D& s, const Point2D& e) : start(s), end(e) {}
};

/**
 * @brief A class for generating shading inside rectangular contours
 *
 * This class implements algorithms for generating hatching lines at a specified angle.
 */
class HatchGenerator {
public:
    /**
     * @brief Generates hatching lines inside a rectangular outline
     * @param contour Rectangle outline (4 points)
     * @param angle The angle of shading in degrees (0-180)
     * @param step Step between the lines
     * @return Vector of hatching lines
     */
    static std::vector<Line2D> generateHatch(
        const std::vector<Point2D>& contour,
        double angle,
        double step
    );

    /**
     * @brief Checks whether the outline is a rectangle
     */
    static bool validateContour(const std::vector<Point2D>& contour);

    /**
     * @brief Generates an SVG representation of the result
     * @param contour The original outline
     * @param hatches Generated hatching lines
     * @param filename File name to save (if empty, the file is not saved)
     * @return A string with SVG content
     */
    static std::string generateSVG(
        const std::vector<Point2D>& contour,
        const std::vector<Line2D>& hatches,
        const std::string& filename = ""
    );

    /**
     * @brief Calculates the bounding box for the contour
     * @param contour The entrance contour
     * @param minPt[out] Lower left point bounding box
     * @param maxPt[out] Upper right point bounding box
     */
    static void calculateBoundingBox(
        const std::vector<Point2D>& contour,
        Point2D& minPt,
        Point2D& maxPt
    );

private:
    /**
     * @brief Rotates a point around its center by a specified angle
     * @param point Starting point
     * @param angle Angle of rotation in degrees
     * @param center Center of rotation
     * @return The rotated point
     */
    static Point2D rotatePoint(const Point2D& point, double angle, const Point2D& center);

    /**
     * @brief Finds the intersection of two segments
     *
     * Uses an algorithm based on parametric equations to find
     * points where two segments intersect.
     *
     * @param p1 The beginning of the first segment
     * @param p2 End of the first segment
     * @param p3 The beginning of the second segment
     * @param p4 End of the second segment
     * @param result[out] Intersection point (if found)
     * @return true if the segments intersect, otherwise false
     */
    static bool findLineBBoxIntersection(
        const Point2D& linePoint,
        double angle,
        const Point2D& bboxMin,
        const Point2D& bboxMax,
        Point2D& start,
        Point2D& end
    );
};