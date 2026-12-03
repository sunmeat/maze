#include "WorldGenerator.hpp"
#include "Random.hpp"

#include <algorithm>
#include <array>
#include <numeric>
#include <stdexcept>
#include <utility>

namespace maze {
namespace {

[[nodiscard]] std::size_t cellIndex(int x, int y, int width) noexcept {
    return static_cast<std::size_t>(y) * static_cast<std::size_t>(width) +
           static_cast<std::size_t>(x);
}

struct Node {
    int x;
    int y;
};

struct Edge {
    int first;
    int second;
};

[[nodiscard]] std::vector<Node> makeNodes(int width, int height) {
    std::vector<Node> nodes;
    const int columns = (width - 1) / 2;
    const int rows = (height - 1) / 2;
    nodes.reserve(static_cast<std::size_t>(columns * rows));
    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < columns; ++x) {
            nodes.push_back({1 + x * 2, 1 + y * 2});
        }
    }
    return nodes;
}

[[nodiscard]] std::vector<int> neighbors(int index, int columns, int rows) {
    const int x = index % columns;
    const int y = index / columns;
    std::vector<int> result;
    result.reserve(4);
    if (x > 0) result.push_back(index - 1);
    if (x + 1 < columns) result.push_back(index + 1);
    if (y > 0) result.push_back(index - columns);
    if (y + 1 < rows) result.push_back(index + columns);
    return result;
}

void carveEdge(std::vector<CellType>& cells, int width, const Node& first, const Node& second) {
    cells[cellIndex(first.x, first.y, width)] = CellType::Floor;
    cells[cellIndex((first.x + second.x) / 2, (first.y + second.y) / 2, width)] = CellType::Floor;
    cells[cellIndex(second.x, second.y, width)] = CellType::Floor;
}

class BacktrackingStrategy final : public GenerationStrategy {
public:
    [[nodiscard]] GenerationAlgorithm algorithm() const noexcept override {
        return GenerationAlgorithm::RecursiveBacktracking;
    }

    void generate(int width, int height, std::vector<CellType>& cells,
                  std::mt19937& random, Difficulty) const override {
        const auto nodes = makeNodes(width, height);
        const int columns = (width - 1) / 2;
        const int rows = (height - 1) / 2;
        std::vector<bool> visited(nodes.size());
        std::vector<int> stack{0};
        visited[0] = true;
        cells[cellIndex(nodes[0].x, nodes[0].y, width)] = CellType::Floor;

        while (!stack.empty()) {
            const int current = stack.back();
            auto adjacent = neighbors(current, columns, rows);
            std::erase_if(adjacent, [&visited](int next) { return visited[next]; });
            if (adjacent.empty()) {
                stack.pop_back();
                continue;
            }
            const int next = adjacent[randomIndex(random, adjacent.size())];
            carveEdge(cells, width, nodes[current], nodes[next]);
            visited[next] = true;
            stack.push_back(next);
        }
    }
};

class PrimStrategy final : public GenerationStrategy {
public:
    [[nodiscard]] GenerationAlgorithm algorithm() const noexcept override {
        return GenerationAlgorithm::RandomizedPrim;
    }

    void generate(int width, int height, std::vector<CellType>& cells,
                  std::mt19937& random, Difficulty) const override {
        const auto nodes = makeNodes(width, height);
        const int columns = (width - 1) / 2;
        const int rows = (height - 1) / 2;
        std::vector<bool> visited(nodes.size());
        const int start = static_cast<int>(randomIndex(random, nodes.size()));
        visited[start] = true;
        cells[cellIndex(nodes[start].x, nodes[start].y, width)] = CellType::Floor;

        std::vector<Edge> frontier;
        const auto addFrontier = [&](int current) {
            for (const int next : neighbors(current, columns, rows)) {
                if (!visited[next]) {
                    frontier.push_back({current, next});
                }
            }
        };
        addFrontier(start);
        while (!frontier.empty()) {
            const auto edgeIndex = randomIndex(random, frontier.size());
            const Edge edge = frontier[edgeIndex];
            frontier[edgeIndex] = frontier.back();
            frontier.pop_back();
            if (visited[edge.second]) {
                continue;
            }
            carveEdge(cells, width, nodes[edge.first], nodes[edge.second]);
            visited[edge.second] = true;
            addFrontier(edge.second);
        }
    }
};

class DisjointSet {
public:
    explicit DisjointSet(std::size_t size) : parent_(size), rank_(size) {
        std::iota(parent_.begin(), parent_.end(), 0);
    }

    int find(int value) {
        if (parent_[value] != value) {
            parent_[value] = find(parent_[value]);
        }
        return parent_[value];
    }

    bool unite(int first, int second) {
        first = find(first);
        second = find(second);
        if (first == second) {
            return false;
        }
        if (rank_[first] < rank_[second]) {
            std::swap(first, second);
        }
        parent_[second] = first;
        if (rank_[first] == rank_[second]) {
            ++rank_[first];
        }
        return true;
    }

private:
    std::vector<int> parent_;
    std::vector<unsigned char> rank_;
};

class KruskalStrategy final : public GenerationStrategy {
public:
    [[nodiscard]] GenerationAlgorithm algorithm() const noexcept override {
        return GenerationAlgorithm::RandomizedKruskal;
    }

    void generate(int width, int height, std::vector<CellType>& cells,
                  std::mt19937& random, Difficulty) const override {
        const auto nodes = makeNodes(width, height);
        const int columns = (width - 1) / 2;
        const int rows = (height - 1) / 2;
        std::vector<Edge> edges;
        edges.reserve(nodes.size() * 2);
        for (int y = 0; y < rows; ++y) {
            for (int x = 0; x < columns; ++x) {
                const int current = y * columns + x;
                if (x + 1 < columns) edges.push_back({current, current + 1});
                if (y + 1 < rows) edges.push_back({current, current + columns});
            }
        }
        deterministicShuffle(edges, random);
        DisjointSet sets(nodes.size());
        for (const auto edge : edges) {
            if (sets.unite(edge.first, edge.second)) {
                carveEdge(cells, width, nodes[edge.first], nodes[edge.second]);
            }
        }
    }
};

class WilsonStrategy final : public GenerationStrategy {
public:
    [[nodiscard]] GenerationAlgorithm algorithm() const noexcept override {
        return GenerationAlgorithm::Wilson;
    }

    void generate(int width, int height, std::vector<CellType>& cells,
                  std::mt19937& random, Difficulty) const override {
        const auto nodes = makeNodes(width, height);
        const int columns = (width - 1) / 2;
        const int rows = (height - 1) / 2;
        std::vector<bool> inTree(nodes.size());
        std::vector<int> walkPosition(nodes.size(), -1);
        const int root = static_cast<int>(randomIndex(random, nodes.size()));
        inTree[root] = true;
        cells[cellIndex(nodes[root].x, nodes[root].y, width)] = CellType::Floor;

        for (std::size_t start = 0; start < nodes.size(); ++start) {
            if (inTree[start]) {
                continue;
            }
            std::vector<int> walk{static_cast<int>(start)};
            walkPosition[start] = 0;
            int current = static_cast<int>(start);
            int treeNeighbor = -1;
            while (treeNeighbor < 0) {
                auto adjacent = neighbors(current, columns, rows);
                const int next = adjacent[randomIndex(random, adjacent.size())];
                if (inTree[next]) {
                    treeNeighbor = next;
                } else if (walkPosition[next] >= 0) {
                    const auto keep = static_cast<std::size_t>(walkPosition[next] + 1);
                    for (std::size_t i = keep; i < walk.size(); ++i) {
                        walkPosition[walk[i]] = -1;
                    }
                    walk.resize(keep);
                    current = next;
                } else {
                    walkPosition[next] = static_cast<int>(walk.size());
                    walk.push_back(next);
                    current = next;
                }
            }

            for (std::size_t i = 0; i < walk.size(); ++i) {
                const int next = i + 1 < walk.size() ? walk[i + 1] : treeNeighbor;
                carveEdge(cells, width, nodes[walk[i]], nodes[next]);
                inTree[walk[i]] = true;
                walkPosition[walk[i]] = -1;
            }
        }
    }
};

class CellularAutomataStrategy final : public GenerationStrategy {
public:
    [[nodiscard]] GenerationAlgorithm algorithm() const noexcept override {
        return GenerationAlgorithm::CellularAutomata;
    }

    void generate(int width, int height, std::vector<CellType>& cells,
                  std::mt19937& random, Difficulty difficulty) const override {
        const int wallPercent = 42 + difficultyIndex(difficulty) * 3;
        for (int y = 1; y < height - 1; ++y) {
            for (int x = 1; x < width - 1; ++x) {
                cells[cellIndex(x, y, width)] =
                    randomIndex(random, 100) < static_cast<std::size_t>(wallPercent)
                    ? CellType::Wall
                    : CellType::Floor;
            }
        }

        for (int iteration = 0; iteration < 4; ++iteration) {
            auto next = cells;
            for (int y = 1; y < height - 1; ++y) {
                for (int x = 1; x < width - 1; ++x) {
                    int wallNeighbors = 0;
                    for (int dy = -1; dy <= 1; ++dy) {
                        for (int dx = -1; dx <= 1; ++dx) {
                            if (dx == 0 && dy == 0) continue;
                            const auto neighbor = cells[cellIndex(x + dx, y + dy, width)];
                            wallNeighbors += neighbor == CellType::Wall ||
                                             neighbor == CellType::Border;
                        }
                    }
                    next[cellIndex(x, y, width)] =
                        wallNeighbors >= 5 ? CellType::Wall : CellType::Floor;
                }
            }
            cells = std::move(next);
        }
    }
};

} // namespace

std::unique_ptr<GenerationStrategy> makeGenerationStrategy(GenerationAlgorithm algorithm) {
    switch (algorithm) {
    case GenerationAlgorithm::RecursiveBacktracking:
        return std::make_unique<BacktrackingStrategy>();
    case GenerationAlgorithm::RandomizedPrim:
        return std::make_unique<PrimStrategy>();
    case GenerationAlgorithm::RandomizedKruskal:
        return std::make_unique<KruskalStrategy>();
    case GenerationAlgorithm::Wilson:
        return std::make_unique<WilsonStrategy>();
    case GenerationAlgorithm::CellularAutomata:
        return std::make_unique<CellularAutomataStrategy>();
    }
    throw std::invalid_argument("Unknown maze generation algorithm");
}

} // namespace maze
