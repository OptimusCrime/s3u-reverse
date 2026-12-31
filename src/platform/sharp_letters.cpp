#include "platform/sharp_letters.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace s3re::platform {

namespace {

constexpr int kPixel = 64;
constexpr int kHalf = 32;
constexpr double kNothing = 1e-6;  // (what a calculated edge may be off)

int Floor(double value) { return static_cast<int>(std::floor(value)); }

struct Point {
    double at[2];  // x, y
};
struct Piece {  // a line (from, to) or a curve
    Point from;
    Point pull;
    Point to;
    bool curved;
};
struct Edge {
    double at;
    int way;  // 1 upwards (rightwards), -1 back
};
struct Span {
    double from;
    double to;
};

std::vector<Piece> PiecesOf(const std::vector<OutlineContour>& contours) {
    std::vector<Piece> pieces;
    for (const OutlineContour& contour : contours) {
        // Between two pulling points lies one of the curve, on a whole 64th.
        OutlineContour points;
        for (std::size_t k = 0; k < contour.size(); ++k) {
            const OutlinePoint& next = contour[(k + 1) % contour.size()];
            points.push_back(contour[k]);
            if (!contour[k].on && !next.on) {
                points.push_back({(contour[k].x + next.x + 1) >> 1, (contour[k].y + next.y + 1) >> 1, true});
            }
        }
        const auto first =
            std::find_if(points.begin(), points.end(), [](const OutlinePoint& point) { return point.on; });
        if (first == points.end() || points.size() < 2) {
            continue;
        }
        std::rotate(points.begin(), first, points.end());
        points.push_back(points.front());
        const auto at = [&](std::size_t k) {
            return Point{{static_cast<double>(points[k].x), static_cast<double>(points[k].y)}};
        };
        for (std::size_t k = 0; k + 1 < points.size();) {
            const bool curved = !points[k + 1].on;
            pieces.push_back({at(k), at(k + 1), at(k + (curved ? 2 : 1)), curved});
            k += curved ? 2 : 1;
        }
    }
    return pieces;
}

double On(double from, double pull, double to, double t) {
    return ((from - 2 * pull + to) * t + 2 * (pull - from)) * t + from;
}

// Where the outline crosses the line on which coordinate `axis` (0 x, 1 y) is `line`.
std::vector<Edge> Crossings(const std::vector<Piece>& pieces, int axis, double line) {
    std::vector<Edge> edges;
    const int other = 1 - axis;
    for (const Piece& piece : pieces) {
        const double from = piece.from.at[axis];
        const double pull = piece.pull.at[axis];
        const double to = piece.to.at[axis];
        if (!piece.curved) {
            if ((from <= line) != (to <= line)) {
                const double t = (line - from) / (to - from);
                edges.push_back(
                    {piece.from.at[other] + t * (piece.to.at[other] - piece.from.at[other]), to > from ? 1 : -1});
            }
            continue;
        }
        // In two parts where the curve turns round.
        const double bend = from - 2 * pull + to;
        const double turn = bend != 0 ? (from - pull) / bend : 0;
        std::array<double, 3> ends{0, 1, 1};
        std::size_t parts = 1;
        if (turn > 0 && turn < 1) {
            ends = {0, turn, 1};
            parts = 2;
        }
        for (std::size_t k = 0; k < parts; ++k) {
            double low = ends[k];
            double high = ends[k + 1];
            const double start = low == 0 ? from : On(from, pull, to, low);
            const double end = high == 1 ? to : On(from, pull, to, high);
            if ((start <= line) == (end <= line)) {
                continue;
            }
            for (int step = 0; step < 40; ++step) {
                const double middle = (low + high) / 2;
                ((On(from, pull, to, middle) <= line) == (start <= line) ? low : high) = middle;
            }
            edges.push_back(
                {On(piece.from.at[other], piece.pull.at[other], piece.to.at[other], low), end > start ? 1 : -1});
        }
    }
    std::sort(edges.begin(), edges.end(),
              [](const Edge& a, const Edge& b) { return a.at != b.at ? a.at < b.at : a.way < b.way; });
    return edges;
}

std::vector<Span> Inside(const std::vector<Edge>& edges) {
    std::vector<Span> spans;
    int winding = 0;
    double from = 0;
    for (const Edge& edge : edges) {
        if (winding == 0) {
            from = edge.at;
        }
        winding += edge.way;
        if (winding == 0) {
            spans.push_back({from, edge.at});
        }
    }
    return spans;
}

}  // namespace

PixelShape SharpLetter(const std::vector<OutlineContour>& contours, ThinParts thin) {
    PixelShape shape;
    const std::vector<Piece> pieces = PiecesOf(contours);
    if (pieces.empty()) {
        return shape;
    }
    int least[2] = {contours[0][0].x, contours[0][0].y};
    int most[2] = {least[0], least[1]};
    for (const OutlineContour& contour : contours) {
        for (const OutlinePoint& point : contour) {
            least[0] = (std::min)(least[0], point.x);
            least[1] = (std::min)(least[1], point.y);
            most[0] = (std::max)(most[0], point.x);
            most[1] = (std::max)(most[1], point.y);
        }
    }
    int first[2];
    int count[2];
    for (int axis = 0; axis < 2; ++axis) {
        first[axis] = Floor(static_cast<double>(least[axis]) / kPixel) - 1;
        count[axis] = Floor(static_cast<double>(most[axis]) / kPixel) + 2 - first[axis];
    }
    shape.left = first[0];
    shape.bottom = first[1];
    shape.width = count[0];
    shape.height = count[1];
    shape.pixels.resize(static_cast<std::size_t>(count[0] * count[1]));

    // The crossings of the lines through the pixels' centres, relative to the first pixel's.
    std::vector<std::vector<Edge>> lines[2];
    for (int axis = 0; axis < 2; ++axis) {
        for (int k = 0; k < count[axis]; ++k) {
            lines[axis].push_back(Crossings(pieces, axis, (first[axis] + k) * kPixel + kHalf));
            for (Edge& edge : lines[axis].back()) {
                edge.at -= first[1 - axis] * kPixel + kHalf;
            }
        }
    }

    // How many edges line `line` of `axis` has between centre `pixel` and the next one.
    const auto between = [&](int axis, int line, int pixel) {
        if (line < 0 || line >= count[axis]) {
            return std::ptrdiff_t{0};
        }
        const double from = pixel * kPixel;
        const std::vector<Edge>& edges = lines[axis][static_cast<std::size_t>(line)];
        return std::count_if(edges.begin(), edges.end(),
                             [&](const Edge& edge) { return edge.at >= from && edge.at < from + kPixel; });
    };
    // A stroke ends here: on one side of the line fewer than two edges go on.
    const auto isEnd = [&](int axis, int line, int pixel) {
        const int other = 1 - axis;
        return between(axis, line + 1, pixel) + between(other, pixel, line) + between(other, pixel + 1, line) < 2 ||
               between(axis, line - 1, pixel) + between(other, pixel, line - 1) + between(other, pixel + 1, line - 1) <
                   2;
    };

    // A pixel is set when its centre is inside or on the edge.
    struct Gap {
        int axis;
        int line;
        int pixel;   // between this one and the next
        int middle;  // to a whole 64th
    };
    std::vector<Gap> gaps;
    for (const int axis : {1, 0}) {
        for (int line = 0; line < count[axis]; ++line) {
            for (const Span& span : Inside(lines[axis][static_cast<std::size_t>(line)])) {
                const int from = -Floor((-span.from + kNothing) / kPixel);
                const int to = Floor((span.to + kNothing) / kPixel);
                if (from > to) {
                    gaps.push_back({axis, line, to, (Floor(span.from + 0.5) + Floor(span.to + 0.5)) >> 1});
                } else {
                    for (int k = from; k <= to; ++k) {
                        axis == 1 ? shape.Set(k, line) : shape.Set(line, k);
                    }
                }
            }
        }
    }
    if (!thin.filled) {
        return shape;
    }
    // The letter's own pixels: those with their centre between its outermost points, at least
    // one. Nothing is set outside of them, and what is as thin as that has no ends.
    int low[2];
    int high[2];
    bool isThin[2];
    for (int axis = 0; axis < 2; ++axis) {
        low[axis] = ((least[axis] + kHalf - 1) >> 6) - first[axis];
        high[axis] = ((most[axis] - kHalf) >> 6) - first[axis];
        isThin[axis] = high[axis] < low[axis];
        high[axis] = (std::max)(high[axis], low[axis]);
    }
    for (const Gap& gap : gaps) {
        const int across = 1 - gap.axis;
        const int x = gap.axis == 1 ? gap.pixel : gap.line;
        const int y = gap.axis == 1 ? gap.line : gap.pixel;
        const int nextX = gap.axis == 1 ? x + 1 : x;
        const int nextY = gap.axis == 1 ? y : y + 1;
        if (shape.At(x, y) || shape.At(nextX, nextY) ||
            (!thin.ends && !isThin[across] && isEnd(gap.axis, gap.line, gap.pixel))) {
            continue;
        }
        const bool isNextNearer = thin.nearer && gap.middle > gap.pixel * kPixel + kHalf;
        if (gap.pixel < high[across] && (isNextNearer || gap.pixel < low[across])) {
            shape.Set(nextX, nextY);
        } else {
            shape.Set(x, y);
        }
    }
    return shape;
}

}  // namespace s3re::platform
