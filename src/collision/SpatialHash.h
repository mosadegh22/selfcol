#pragma once

#include <cstdint>
#include <unordered_map>
#include <vector>

#include <maya/MPointArray.h>

namespace selfcol::collision {

class SpatialHash
{
public:
    explicit SpatialHash(double cellSize);

    void rebuild(const MPointArray& points);
    [[nodiscard]] std::vector<std::uint32_t> query(const MPoint& point) const;
    [[nodiscard]] double cellSize() const noexcept;

private:
    struct Cell
    {
        int x = 0;
        int y = 0;
        int z = 0;

        bool operator==(const Cell& other) const noexcept;
    };

    struct CellHash
    {
        std::size_t operator()(const Cell& cell) const noexcept;
    };

    [[nodiscard]] Cell cellFor(const MPoint& point) const;

    double m_cellSize;
    std::unordered_map<Cell, std::vector<std::uint32_t>, CellHash> m_buckets;
};

} // namespace selfcol::collision
