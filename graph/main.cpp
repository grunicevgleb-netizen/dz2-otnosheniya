#include <algorithm>
#include <cstdint>
#include <iostream>
#include <queue>
#include <random>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

using Graph = std::vector<std::vector<int>>;
struct Generated {
  Graph g;
  std::vector<int> degree;
};
Generated generate(int n, int m, int groups, int within, std::uint32_t seed) {
  std::mt19937 rng(seed);
  std::unordered_set<std::uint64_t> arcs;
  Graph g(n);
  std::vector<int> degree(n);
  while (static_cast<int>(arcs.size()) < m) {
    int u = static_cast<int>(rng() % n), v;
    if (static_cast<int>(rng() % 100) < within) {
      int begin = (u * groups / n) * n / groups;
      int end = ((u * groups / n) + 1) * n / groups;
      v = begin + static_cast<int>(rng() % (end - begin));
    } else
      v = static_cast<int>(rng() % n);
    if (u == v)
      continue;
    std::uint64_t key = static_cast<std::uint64_t>(u) * n + v;
    if (!arcs.insert(key).second)
      continue;
    g[u].push_back(v);
    g[v].push_back(u);
    ++degree[u];
    ++degree[v];
  }
  return {std::move(g), std::move(degree)};
}
std::vector<int> bfs(const Graph &g, int source,
                     const std::vector<bool> &removed) {
  std::vector<int> d(g.size(), -1);
  if (removed[source])
    return d;
  std::queue<int> q;
  d[source] = 0;
  q.push(source);
  while (!q.empty()) {
    int u = q.front();
    q.pop();
    for (int v : g[u])
      if (!removed[v] && d[v] < 0) {
        d[v] = d[u] + 1;
        q.push(v);
      }
  }
  return d;
}
void analyze(const std::string &name, const Graph &g,
             const std::vector<int> &degree, int hubs, int samples,
             std::uint32_t seed) {
  int n = static_cast<int>(g.size());
  std::vector<int> order(n);
  for (int i = 0; i < n; ++i)
    order[i] = i;
  std::sort(order.begin(), order.end(), [&](int a, int b) {
    return degree[a] == degree[b] ? a < b : degree[a] > degree[b];
  });
  std::vector<bool> removed(n, false);
  for (int i = 0; i < hubs; ++i)
    removed[order[i]] = true;
  std::vector<bool> seen(n, false);
  int components = 0, largest = 0, root = -1;
  for (int u = 0; u < n; ++u)
    if (!removed[u] && !seen[u]) {
      auto d = bfs(g, u, removed);
      int size = 0;
      for (int v = 0; v < n; ++v)
        if (d[v] >= 0) {
          seen[v] = true;
          ++size;
        }
      ++components;
      if (size > largest) {
        largest = size;
        root = u;
      }
    }
  std::mt19937 rng(seed);
  int good = 0, best = 0, witness_u = -1, witness_v = -1;
  for (int k = 0; k < samples; ++k) {
    int u, v;
    do {
      u = rng() % n;
    } while (removed[u]);
    do {
      v = rng() % n;
    } while (removed[v] || u == v);
    auto d = bfs(g, u, removed);
    if (d[v] >= 0 && d[v] <= 6)
      ++good;
    for (int j = 0; j < n; ++j)
      if (d[j] > best) {
        best = d[j];
        witness_u = u;
        witness_v = j;
      }
  }
  std::cout << name << " components=" << components << " largest=" << largest
            << " remaining=" << (n - hubs)
            << " largest_fraction=" << static_cast<double>(largest) / (n - hubs)
            << " sampled_pairs=" << samples
            << " fraction_le_6=" << static_cast<double>(good) / samples
            << " diameter_lower_bound=" << best << " witness=" << witness_u
            << ',' << witness_v << " root=" << root << '\n';
}
int main(int argc, char **argv) {
  try {
    if (argc == 2 && std::string(argv[1]) == "--test") {
      Graph g = {{1}, {0, 2}, {1}, {}};
      std::vector<bool> removed(4, false);
      auto d = bfs(g, 0, removed);
      if (d[0] != 0 || d[1] != 1 || d[2] != 2 || d[3] != -1)
        throw std::runtime_error("BFS test failed");
      removed[1] = true;
      d = bfs(g, 0, removed);
      if (d[2] != -1)
        throw std::runtime_error("removal test failed");
      auto a = generate(100, 300, 10, 80, 42),
           b = generate(100, 300, 10, 80, 42);
      if (a.g != b.g || a.degree != b.degree)
        throw std::runtime_error("reproducibility test failed");
      long long degree_sum = 0;
      for (int x : a.degree)
        degree_sum += x;
      if (degree_sum != 600)
        throw std::runtime_error("degree test failed");
      std::cout << "All graph tests passed\n";
      return 0;
    }
    int n = 10000, m = 50000, samples = 100;
    if (argc > 1)
      n = std::stoi(argv[1]);
    if (argc > 2)
      m = std::stoi(argv[2]);
    if (argc > 3)
      samples = std::stoi(argv[3]);
    if (n < 100 || n % 20 != 0 || m < n ||
        static_cast<std::uint64_t>(m) >
            static_cast<std::uint64_t>(n) * (n - 1) ||
        samples <= 0)
      throw std::runtime_error(
          "n must be a multiple of 20 and >=100; check m and samples");
    for (auto config : std::vector<std::pair<int, int>>{
             {10, 80}, {10, 0}, {10, 40}, {20, 80}}) {
      auto [groups, within] = config;
      auto x = generate(n, m, groups, within, 42);
      std::string label = "groups=" + std::to_string(groups) +
                          " within=" + std::to_string(within);
      analyze(label, x.g, x.degree, 0, samples, 100);
      if (within == 80 && groups == 10)
        analyze(label + " after_hubs", x.g, x.degree, 10, samples, 100);
    }
  } catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
