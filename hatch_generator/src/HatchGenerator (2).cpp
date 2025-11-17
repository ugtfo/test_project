#include "HatchGenerator.h"
#include <algorithm>
#include <sstream>
#include <fstream>
#include <iostream>
#include <cmath>
#include <stdexcept>
#include <limits>

const double PI = 3.14159265358979323846;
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

// Функция для нахождения пересечения двух отрезков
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

    if (t >= 0 && t <= 1 && u >= 0 && u <= 1) {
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

    // Находим bounding box
    Point2D bboxMin, bboxMax;
    calculateBoundingBox(contour, bboxMin, bboxMax);

    double width = bboxMax.x - bboxMin.x;
    double height = bboxMax.y - bboxMin.y;

    // Нормализуем угол
    angle = std::fmod(angle, 180.0);
    if (angle < 0) angle += 180.0;

    std::cout << "DEBUG: Generating hatch for angle " << angle << "°, step " << step << std::endl;
    std::cout << "DEBUG: BBox: (" << bboxMin.x << "," << bboxMin.y << ") to ("
        << bboxMax.x << "," << bboxMax.y << ")" << std::endl;

    // Упрощенный алгоритм: генерируем длинные линии и обрезаем по контуру
    double diagonal = std::sqrt(width * width + height * height);

    // Создаем линии, которые гарантированно покрывают весь bounding box
    if (std::abs(angle) < EPSILON || std::abs(angle - 180.0) < EPSILON) {
        // Горизонтальные линии
        for (double y = bboxMin.y + step; y < bboxMax.y - EPSILON; y += step) {
            hatches.emplace_back(
                Point2D(bboxMin.x - width, y),  // Начинаем слева от bbox
                Point2D(bboxMax.x + width, y)   // Заканчиваем справа от bbox
            );
        }
    }
    else if (std::abs(angle - 90.0) < EPSILON) {
        // Вертикальные линии
        for (double x = bboxMin.x + step; x < bboxMax.x - EPSILON; x += step) {
            hatches.emplace_back(
                Point2D(x, bboxMin.y - height),  // Начинаем снизу от bbox
                Point2D(x, bboxMax.y + height)   // Заканчиваем сверху от bbox
            );
        }
    }
    else {
        // Диагональные линии - УПРОЩЕННАЯ ВЕРСИЯ
        // Просто рисуем линии под углом через весь bounding box

        double rad = angle * PI / 180.0;
        double cosA = std::cos(rad);
        double sinA = std::sin(rad);

        // Вычисляем расстояние между линиями в направлении, перпендикулярном углу
        double normalAngle = angle + 90.0;
        double normalRad = normalAngle * PI / 180.0;
        Point2D normal(std::cos(normalRad), std::sin(normalRad));

        // Проекции углов bounding box на нормаль
        std::vector<double> projections;
        projections.push_back(bboxMin.x * normal.x + bboxMin.y * normal.y);
        projections.push_back(bboxMin.x * normal.x + bboxMax.y * normal.y);
        projections.push_back(bboxMax.x * normal.x + bboxMin.y * normal.y);
        projections.push_back(bboxMax.x * normal.x + bboxMax.y * normal.y);

        double minProj = *std::min_element(projections.begin(), projections.end());
        double maxProj = *std::max_element(projections.begin(), projections.end());

        std::cout << "DEBUG: minProj=" << minProj << ", maxProj=" << maxProj << std::endl;

        // Генерируем линии
        for (double d = minProj + step; d <= maxProj - EPSILON; d += step) {
            // Вычисляем точку на линии
            Point2D pointOnLine;

            // Находим точку на линии, используя нормаль
            if (std::abs(normal.x) > EPSILON) {
                pointOnLine.x = (d - bboxMin.y * normal.y) / normal.x;
                pointOnLine.y = bboxMin.y;
            }
            else {
                pointOnLine.x = bboxMin.x;
                pointOnLine.y = (d - bboxMin.x * normal.x) / normal.y;
            }

            // Создаем длинную линию под углом через эту точку
            Point2D start, end;

            // Линия должна быть достаточно длинной, чтобы пересекать bounding box
            double lineLength = diagonal * 2;

            start.x = pointOnLine.x - lineLength * cosA;
            start.y = pointOnLine.y - lineLength * sinA;

            end.x = pointOnLine.x + lineLength * cosA;
            end.y = pointOnLine.y + lineLength * sinA;

            hatches.emplace_back(start, end);

            std::cout << "DEBUG: Line at d=" << d << " from (" << start.x << "," << start.y
                << ") to (" << end.x << "," << end.y << ")" << std::endl;
        }
    }

    std::cout << "DEBUG: Generated " << hatches.size() << " raw lines" << std::endl;

    // Теперь обрезаем линии по контуру прямоугольника
    std::vector<Line2D> clippedHatches;

    for (const auto& hatch : hatches) {
        std::vector<Point2D> intersections;

        // Находим пересечения со всеми сторонами прямоугольника
        for (size_t i = 0; i < contour.size(); ++i) {
            Point2D p1 = contour[i];
            Point2D p2 = contour[(i + 1) % contour.size()];
            Point2D intersection;

            if (lineSegmentIntersection(hatch.start, hatch.end, p1, p2, intersection)) {
                intersections.push_back(intersection);
            }
        }

        // Если нашли 2 пересечения, создаем обрезанную линию
        if (intersections.size() == 2) {
            clippedHatches.emplace_back(intersections[0], intersections[1]);
        }
        else if (intersections.size() > 2) {
            // Иногда может быть больше 2 пересечений - берем самые дальние
            Point2D minPoint = intersections[0];
            Point2D maxPoint = intersections[0];

            for (const auto& p : intersections) {
                double distMin = std::hypot(p.x - hatch.start.x, p.y - hatch.start.y);
                double distMax = std::hypot(p.x - hatch.end.x, p.y - hatch.end.y);

                if (distMin < std::hypot(minPoint.x - hatch.start.x, minPoint.y - hatch.start.y)) {
                    minPoint = p;
                }
                if (distMax < std::hypot(maxPoint.x - hatch.end.x, maxPoint.y - hatch.end.y)) {
                    maxPoint = p;
                }
            }

            clippedHatches.emplace_back(minPoint, maxPoint);
        }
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

    // Фон
    svg << "  <rect x=\"" << (minPt.x - padding) << "\" y=\"" << (minPt.y - padding)
        << "\" width=\"" << width << "\" height=\"" << height
        << "\" fill=\"white\"/>\n";

    // Контур
    svg << "  <polygon points=\"";
    for (const auto& point : contour) {
        svg << point.x << "," << point.y << " ";
    }
    svg << "\" fill=\"none\" stroke=\"blue\" stroke-width=\"0.2\"/>\n";

    // Линии штриховки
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