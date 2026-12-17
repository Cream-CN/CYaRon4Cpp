// Corresponds to cyaron/examples/test_polygon.py: a random convex hull and a
// random simple polygon, with perimeter and area.
// SPDX-License-Identifier: LGPL-3.0-or-later
#include <cmath>

#include <cyaron/cyaron.hpp>

using namespace cyaron;

int main(int argc, char** argv) {
    process_args(argc, argv);

    const Polygon hull = Polygon::convex_hull(
        300, {.fx = [](double x) { return std::floor(x * 1000); }, .fy = [](double y) { return std::floor(y * 1000); }});
    log::print("random convex hull of size 300:");
    log::print(hull);
    log::print("perimeter:");
    log::print(hull.perimeter());
    log::print("area:");
    log::print(hull.area());

    const auto raw = Vector::random_float_vector(300, {Range(1000), Range(1000)});
    std::vector<Point> points;
    points.reserve(raw.size());
    for (const auto& row : raw) points.emplace_back(row[0], row[1]);

    const Polygon polygon = Polygon::simple_polygon(points);
    log::print("random simple polygon of size 300:");
    log::print(polygon);
    log::print("perimeter:");
    log::print(polygon.perimeter());
    log::print("area:");
    log::print(polygon.area());
    return 0;
}