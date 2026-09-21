#include "collision/SpatialHash.h"

#include <algorithm>
#include <cmath>
#include <functional>

namespace selfcol::collision {

SpatialHash::SpatialHash(double cellSize)
    : m_cellSize(std::max(cellSize, 1.0e-8))
{
}

bool SpatialHash::Cell::operator==(const Cell& other) const noexcept
{
    return x == other.x && y == other.y && z == other.z;
}

std::size_t SpatialHash::CellHash::operator()(const Cell& cell) const noexcept
{
    const std::size_t hx = std::hash<int>{}(cell.x);
    const std::size_t hy = std::hash<int>{}(cell.y);
    const std::size_t hz = std::hash<int>{}(cell.z);
    return hx ^ (hy << 1U) ^ (hz << 2U);
}

SpatialHash::Cell SpatialHash::cellFor(const MPoint& point) const
{
    return {
        static_cast<int>(std::floor(point.x / m_cellSize)),
        static_cast<int>(std::floor(point.y / m_cellSize)),
        static_cast<int>(std::floor(point.z / m_cellSize))};
}

void SpatialHash::rebuild(const MPointArray& points)
{
    m_buckets.clear();
    m_buckets.reserve(points.length());

    for (unsigned int index = 0; index < points.length(); ++index) {
        m_buckets[cellFor(points[index])].push_back(index);
    }
}

std::vector<std::uint32_t> SpatialHash::query(const MPoint& point) const
{
    std::vector<std::uint32_t> candidates;
    const Cell center = cellFor(point);

    for (int z = -1; z <= 1; ++z) {
        for (int y = -1; y <= 1; ++y) {
            for (int x = -1; x <= 1; ++x) {
                const Cell neighbor{center.x + x, center.y + y, center.z + z};
                const auto bucket = m_buckets.find(neighbor);
                if (bucket != m_buckets.end()) {
                    candidates.insert(candidates.end(), bucket->second.begin(), bucket->second.end());
                }
            }
        }
    }
    return candidates;
}

double SpatialHash::cellSize() const noexcept
{
    return m_cellSize;
}

} // namespace selfcol::collision
