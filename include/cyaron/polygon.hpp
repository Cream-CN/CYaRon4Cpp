// CYaRon4Cpp - Polygon, mirrors cyaron/polygon.py
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "cyaron/consts.hpp"
#include "cyaron/random.hpp"
#include "cyaron/str.hpp"

namespace cyaron {

struct Point {
    double x = 0.0;
    double y = 0.0;

    Point() = default;
    Point(double x_value, double y_value) : x(x_value), y(y_value) {}

    bool operator<(const Point& other) const { return x != other.x ? x < other.x : y < other.y; }
    bool operator==(const Point& other) const { return x == other.x && y == other.y; }
    bool operator!=(const Point& other) const { return !(*this == other); }
};

struct ConvexHullOptions {
    std::function<double(double)> fx;
    std::function<double(double)> fy;
    bool strict = false;
};

namespace detail {

// GCC folds sin(x) and cos(x) of the same argument into one glibc sincos()
// call from -O1 on, and glibc's sincos() can differ from separate sin()/cos()
// by one ulp. CPython's math.sin/math.cos always call the separate functions,
// so going through a volatile function pointer keeps both results bit-equal.
inline double trig_sin(double value) {
    double (*volatile function)(double) = static_cast<double (*)(double)>(std::sin);
    return function(value);
}

inline double trig_cos(double value) {
    double (*volatile function)(double) = static_cast<double (*)(double)>(std::cos);
    return function(value);
}

}  // namespace detail

class Polygon {
public:
    using ConvexHullOptions = cyaron::ConvexHullOptions;

    std::vector<Point> points;

    Polygon() = default;
    explicit Polygon(std::vector<Point> value) : points(std::move(value)) {}
    Polygon(std::initializer_list<Point> value) : points(value) {}

    // Integer coordinates print as integers (as they would in Python), other
    // values use repr(float).
    static std::string point_to_str(const Point& point) {
        return coordinate_to_str(point.x) + " " + coordinate_to_str(point.y);
    }

    std::string to_str() const {
        std::string out;
        for (const auto& point : points) {
            if (!out.empty()) out.push_back('\n');
            out += point_to_str(point);
        }
        return out;
    }

    std::string str() const { return to_str(); }

    double perimeter() const {
        double total = 0.0;
        for (std::size_t i = 0; i < points.size(); ++i) {
            const Point& a = points[i];
            const Point& b = points[(i + 1) % points.size()];
            total += std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y));
        }
        return total;
    }

    double area() const {
        double total = 0.0;
        for (std::size_t i = 0; i < points.size(); ++i) {
            const Point& a = points[i];
            const Point& b = points[(i + 1) % points.size()];
            total += a.x * b.y - a.y * b.x;
        }
        if (total < 0) total = -total;
        return total / 2.0;
    }

    static Polygon convex_hull(int n, const ConvexHullOptions& options = {}) {
        if (n <= 0) return Polygon();
        auto fx = options.fx ? options.fx : std::function<double(double)>([](double x) { return x; });
        auto fy = options.fy ? options.fy : std::function<double(double)>([](double y) { return y; });
        const bool strict = options.strict;

        long long sz = static_cast<long long>(n) * 2;
        std::vector<Point> result;
        while (static_cast<int>(result.size()) < n) {
            std::vector<Point> cloud;
            cloud.reserve(static_cast<std::size_t>(sz));
            long long randomize_prob = sz / 10 + 1;
            if (randomize_prob < 10) randomize_prob = 10;
            for (long long i = 0; i < sz; ++i) {
                const double angle = uniform(0, 2 * PI);
                double x = 0.5 + detail::trig_cos(angle) * 0.48;
                double y = 0.5 + detail::trig_sin(angle) * 0.48;
                if (randint<long long>(0, randomize_prob) == 0) {
                    x += uniform(-0.005, 0.005);
                    y += uniform(-0.005, 0.005);
                }
                cloud.emplace_back(fx(x), fy(y));
            }
            std::sort(cloud.begin(), cloud.end());
            cloud.erase(std::unique(cloud.begin(), cloud.end()), cloud.end());

            std::vector<Point> stack;
            for (const auto& point : cloud) {
                while (stack.size() >= 2) {
                    const Point& a = stack[stack.size() - 1];
                    const Point& b = point;
                    const Point& o = stack[stack.size() - 2];
                    const double cross = (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x);
                    if (cross > 0 || (cross == 0 && !strict)) break;
                    stack.pop_back();
                }
                stack.push_back(point);
            }
            const std::size_t g = stack.size() + 1;
            if (!cloud.empty()) {
                for (std::size_t i = cloud.size() - 1; i-- > 0;) {
                    while (stack.size() >= g) {
                        const Point& a = stack[stack.size() - 1];
                        const Point& b = cloud[i];
                        const Point& o = stack[stack.size() - 2];
                        const double cross = (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x);
                        if (cross > 0 || (cross == 0 && !strict)) break;
                        stack.pop_back();
                    }
                    stack.push_back(cloud[i]);
                }
            }
            if (!stack.empty()) stack.pop_back();
            result = std::move(stack);
            sz = static_cast<long long>(static_cast<double>(sz) * 1.7) + 3;
        }

        std::vector<int> ids(result.size());
        for (std::size_t i = 0; i < ids.size(); ++i) ids[i] = static_cast<int>(i);
        shuffle(ids);
        ids.resize(static_cast<std::size_t>(n));
        std::sort(ids.begin(), ids.end());

        std::vector<Point> output;
        output.reserve(static_cast<std::size_t>(n));
        for (int id : ids) output.push_back(result[static_cast<std::size_t>(id)]);
        return Polygon(std::move(output));
    }

    static Polygon simple_polygon(std::vector<Point> points) {
        shuffle(points);
        if (points.size() <= 3) return Polygon(std::move(points));

        const Point& p0 = points[0];
        const Point& p1 = points[1];
        const double line[3] = {p1.y - p0.y, p0.x - p1.x, -p0.x * p1.y + p0.y * p1.x};

        std::vector<Point> sides[2];
        sides[0].push_back(points[0]);
        sides[0].push_back(points[1]);
        sides[1].push_back(points[1]);
        sides[1].push_back(points[0]);
        for (std::size_t i = 2; i < points.size(); ++i) {
            const bool positive = line[0] * points[i].x + line[1] * points[i].y + line[2] >= 0;
            sides[positive ? 1 : 0].push_back(points[i]);
        }
        std::vector<Point> pa = conquer(sides[0]);
        std::vector<Point> pb = conquer(sides[1]);
        if (!pa.empty()) pa.erase(pa.begin());
        if (!pb.empty()) pb.erase(pb.begin());
        pa.insert(pa.end(), pb.begin(), pb.end());
        return Polygon(std::move(pa));
    }

private:
    static std::string coordinate_to_str(double value) {
        if (std::isfinite(value) && value == std::floor(value) && std::fabs(value) < 1e15) {
            return detail::py_repr_signed(static_cast<long long>(value));
        }
        return detail::py_repr_double(value);
    }

    // Polygon.__conquer: build a path points[0] -> points[1] visiting every point.
    static std::vector<Point> conquer(const std::vector<Point>& points) {
        if (points.size() <= 2) return points;
        if (points.size() == 3) {
            std::vector<Point> swapped = points;
            std::swap(swapped[1], swapped[2]);
            return swapped;
        }
        const std::size_t divide_id =
            static_cast<std::size_t>(randint<long long>(2, static_cast<long long>(points.size()) - 1));
        const Point divide_point1 = points[divide_id];
        const double divide_k = uniform(0.01, 0.99);
        const Point divide_point2{divide_k * (points[1].x - points[0].x) + points[0].x,
                                  divide_k * (points[1].y - points[0].y) + points[0].y};

        const double divide_line[3] = {divide_point2.y - divide_point1.y, divide_point1.x - divide_point2.x,
                                       -divide_point1.x * divide_point2.y + divide_point1.y * divide_point2.x};

        auto side = [&divide_line](const Point& point) {
            return divide_line[0] * point.x + divide_line[1] * point.y + divide_line[2] >= 0;
        };
        const bool p0 = side(points[0]);
        const bool p1 = side(points[1]);
        if (p0 == p1) return conquer(points);  // bad divide point, retry

        std::vector<Point> sides[2];
        sides[p0 ? 1 : 0].push_back(points[0]);
        sides[p0 ? 1 : 0].push_back(divide_point1);
        sides[p0 ? 0 : 1].push_back(divide_point1);
        sides[p0 ? 0 : 1].push_back(points[1]);
        for (std::size_t i = 2; i < points.size(); ++i) {
            if (i == divide_id) continue;
            sides[side(points[i]) ? 1 : 0].push_back(points[i]);
        }
        std::vector<Point> pa = conquer(sides[p0 ? 1 : 0]);
        std::vector<Point> pb = conquer(sides[p0 ? 0 : 1]);
        if (!pb.empty()) pb.erase(pb.begin());
        pa.insert(pa.end(), pb.begin(), pb.end());
        return pa;
    }
};

inline std::string to_string(const Polygon& polygon) { return polygon.to_str(); }

}  // namespace cyaron