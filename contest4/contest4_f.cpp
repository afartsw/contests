#include <algorithm>
#include <iostream>
#include <stack>
#include <vector>

struct Edge {
  int to_node;
  int edge_id;
};

struct BridgeData {
  std::vector<int> tin;
  std::vector<int> low;
  std::vector<bool> is_bridge;
  int timer = 0;
};

struct BridgeTreeData {
  std::vector<int> comp_id;
  std::vector<std::vector<int>> tree;
  std::vector<int> depth;
  std::vector<std::vector<int>> up;
  int max_log = 1;
};

struct GraphData {
  int city_count = 0;
  int road_count = 0;
  int finish_node = 0;
  std::vector<std::vector<Edge>> adj;
};

struct DFSStep {
  int vertex;
  int parent_edge;
  size_t next_idx;
  bool entered;
};

template <typename Visitor>
void RunIterativeDFS(int start_node, const GraphData& graph, Visitor& visitor) {
  std::vector<bool> visited(graph.city_count + 1, false);
  std::stack<DFSStep> dfs_stack;
  dfs_stack.push({start_node, -1, 0, false});

  while (!dfs_stack.empty()) {
    auto& current = dfs_stack.top();
    if (!current.entered) {
      if (visited[current.vertex]) {
        dfs_stack.pop();
        continue;
      }
      visited[current.vertex] = true;
      visitor.EnterVertex(current.vertex);
      current.entered = true;
    }

    if (current.next_idx < graph.adj[current.vertex].size()) {
      const auto& edge = graph.adj[current.vertex][current.next_idx++];
      if (edge.edge_id == current.parent_edge) {
        continue;
      }
      if (visited[edge.to_node]) {
        visitor.VisitBackEdge(current.vertex, edge.to_node);
      } else {
        dfs_stack.push({edge.to_node, edge.edge_id, 0, false});
      }
    } else {
      int finished_vertex = current.vertex;
      int incoming_edge = current.parent_edge;
      dfs_stack.pop();
      if (!dfs_stack.empty()) {
        visitor.FinishChild(dfs_stack.top().vertex, finished_vertex, incoming_edge);
      }
      visitor.ExitVertex(finished_vertex);
    }
  }
}

struct BridgeVisitor {
  BridgeData& bridge_data;

  void EnterVertex(int vertex) {
    bridge_data.tin[vertex] = bridge_data.low[vertex] = ++bridge_data.timer;
  }

  void VisitBackEdge(int vertex, int to_node) {
    bridge_data.low[vertex] = std::min(bridge_data.low[vertex], bridge_data.tin[to_node]);
  }

  void FinishChild(int parent_node, int child_node, int edge_id) {
    bridge_data.low[parent_node] = std::min(bridge_data.low[parent_node], bridge_data.low[child_node]);
    if (bridge_data.low[child_node] > bridge_data.tin[parent_node]) {
      bridge_data.is_bridge[edge_id] = true;
    }
  }

  void ExitVertex(int) {}
};

struct ComponentVisitor {
  const std::vector<bool>& is_bridge;
  std::vector<int>& comp_id;
  int current_comp;

  void EnterVertex(int vertex) {
    comp_id[vertex] = current_comp;
  }

  void VisitBackEdge(int, int) {}
  void FinishChild(int, int, int) {}
  void ExitVertex(int) {}
};

void LcaDFS(int vertex, int parent_node, int current_depth, BridgeTreeData& lca_data) {
  lca_data.depth[vertex] = current_depth;
  lca_data.up[vertex][0] = parent_node;
  for (int step = 1; step < lca_data.max_log; ++step) {
    lca_data.up[vertex][step] = lca_data.up[lca_data.up[vertex][step - 1]][step - 1];
  }
  for (int neighbor : lca_data.tree[vertex]) {
    if (neighbor != parent_node) {
      LcaDFS(neighbor, vertex, current_depth + 1, lca_data);
    }
  }
}

int GetLCA(int first_node, int second_node, const BridgeTreeData& lca_data) {
  if (lca_data.depth[first_node] < lca_data.depth[second_node]) {
    std::swap(first_node, second_node);
  }

  for (int step = lca_data.max_log - 1; step >= 0; --step) {
    if (lca_data.depth[first_node] - (1 << step) >= lca_data.depth[second_node]) {
      first_node = lca_data.up[first_node][step];
    }
  }
  if (first_node == second_node) {
    return first_node;
  }
  for (int step = lca_data.max_log - 1; step >= 0; --step) {
    if (lca_data.up[first_node][step] != lca_data.up[second_node][step]) {
      first_node = lca_data.up[first_node][step];
      second_node = lca_data.up[second_node][step];
    }
  }
  return lca_data.up[first_node][0];
}

GraphData ReadInput() {
  GraphData graph;
  std::cin >> graph.city_count >> graph.road_count;
  std::cin >> graph.finish_node;

  graph.adj.resize(graph.city_count + 1);
  for (int index = 0; index < graph.road_count; ++index) {
    int first_city = 0;
    int second_city = 0;
    std::cin >> first_city >> second_city;
    graph.adj[first_city].push_back({second_city, index});
    graph.adj[second_city].push_back({first_city, index});
  }
  return graph;
}

BridgeTreeData BuildBridgeTree(const GraphData& graph) {
  BridgeData bridge_data{
      std::vector<int>(graph.city_count + 1, 0),
      std::vector<int>(graph.city_count + 1, 0),
      std::vector<bool>(graph.road_count, false),
      0
  };
  BridgeVisitor bridge_visitor{bridge_data};
  RunIterativeDFS(1, graph, bridge_visitor);

  BridgeTreeData bridge_tree;
  bridge_tree.comp_id.assign(graph.city_count + 1, 0);
  int comp_count = 0;
  for (int city = 1; city <= graph.city_count; ++city) {
    if (bridge_tree.comp_id[city] == 0) {
      ++comp_count;
      ComponentVisitor comp_visitor{bridge_data.is_bridge, bridge_tree.comp_id, comp_count};
      std::vector<int> stack_nodes = {city};
      comp_visitor.EnterVertex(city);
      while (!stack_nodes.empty()) {
        int curr_city = stack_nodes.back();
        stack_nodes.pop_back();
        for (const auto& edge : graph.adj[curr_city]) {
          if (bridge_tree.comp_id[edge.to_node] == 0 && !bridge_data.is_bridge[edge.edge_id]) {
            comp_visitor.EnterVertex(edge.to_node);
            stack_nodes.push_back(edge.to_node);
          }
        }
      }
    }
  }

  bridge_tree.tree.resize(comp_count + 1);
  for (int city = 1; city <= graph.city_count; ++city) {
    for (const auto& edge : graph.adj[city]) {
      if (bridge_data.is_bridge[edge.edge_id]) {
        int comp_first = bridge_tree.comp_id[city];
        int comp_second = bridge_tree.comp_id[edge.to_node];
        if (comp_first < comp_second) {
          bridge_tree.tree[comp_first].push_back(comp_second);
          bridge_tree.tree[comp_second].push_back(comp_first);
        }
      }
    }
  }

  int max_log = 1;
  while ((1 << max_log) <= comp_count + 1) {
    ++max_log;
  }
  bridge_tree.max_log = max_log;
  bridge_tree.depth.assign(comp_count + 1, 0);
  bridge_tree.up.assign(comp_count + 1, std::vector<int>(bridge_tree.max_log, 0));

  int root_comp = bridge_tree.comp_id[graph.finish_node];
  LcaDFS(root_comp, root_comp, 0, bridge_tree);
  return bridge_tree;
}

void ProcessQueries(const BridgeTreeData& bridge_tree) {
  int query_count = 0;
  std::cin >> query_count;
  for (int query = 0; query < query_count; ++query) {
    int start_first = 0;
    int start_second = 0;
    std::cin >> start_first >> start_second;
    int comp_first = bridge_tree.comp_id[start_first];
    int comp_second = bridge_tree.comp_id[start_second];
    int ancestor = GetLCA(comp_first, comp_second, bridge_tree);
    std::cout << bridge_tree.depth[ancestor] << "\n";
  }
}

int main() {
  GraphData graph = ReadInput();
  BridgeTreeData bridge_tree = BuildBridgeTree(graph);
  ProcessQueries(bridge_tree);
  return 0;
}
