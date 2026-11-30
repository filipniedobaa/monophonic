#include <iostream>
#include <vector>
#include <algorithm>
#include <set>
#include <map>

using Solution = std::vector<bool>;
struct Graph
{
    int size;
    std::vector<std::set<int>> edges;
    std::vector<std::vector<bool>> adj;

    explicit Graph(int n) : size(n), edges(n), adj(n, std::vector<bool>(n)) {}

    void addEdge(int u, int v)
    {
        edges[u].insert(v);
        edges[v].insert(u);
        adj[u][v] = adj[v][u] = true;
    }

    static Graph fromEdges(const std::vector<std::pair<int,int>>& list, int n)
    {
        Graph g(n);
        for (auto [u, v] : list) g.addEdge(u, v);
        return g;
    }

    static Graph fromAdjLists(const std::vector<std::vector<int>>& lists, int n)
    {
        Graph g(n);
        for (int i = 0; i < (int)lists.size(); i++)
            for (int j : lists[i]) g.addEdge(i, j);
        return g;
    }
};

struct Bipartite : public Graph
{
    int sizeA;
    /*Bipartite(int sizeA, std::vector<std::pair<int,int>> edges, int graphSize) : Graph(edges,graphSize), sizeA(sizeA)
    {
        if(sizeA >= edges.size()) throw std::runtime_error("Invalid graph");
        adj = std::vector<std::vector<bool>>(edges.size(), std::vector<bool>(edges.size()));
        for(int i = 0; i < edges.size(); i++)
        {
            for(int neigh : edges[i])
            {
                if(neigh == i) throw std::runtime_error("self edge");
                if((neigh <  sizeA && i <  sizeA)
                || (neigh >= sizeA && i >= sizeA)) throw std::runtime_error("Graph is not bipartite");
                
                adj[i][neigh] = adj[neigh][i] = true;
            }
        } 
    }*/
};

void dfs(Graph & g, std::vector<int>& path, std::vector<bool>& onPath,
         const Solution& solution, std::vector<bool>& covered)
{
    int last = path.back();
    if (path.size() >= 2 && solution[last])          // reached another S-vertex
        for (int v : path) covered[v] = true;   // keep going, path may continue

    for (int x : g.edges[last]) {
        if (onPath[x]) continue;
        bool chord = false;                     // x may only touch 'last'
        for (size_t i = 0; i + 1 < path.size(); i++)
            if (g.adj[path[i]][x]) { chord = true; break; }
        if (chord) continue;

        path.push_back(x); onPath[x] = true;
        dfs(g, path, onPath, solution, covered);
        path.pop_back();   onPath[x] = false;   // backtrack
    }
}


bool checkSolution(Graph & g, const Solution & solution)
{
    std::vector<bool> covered(g.size);
    for(int i = 0; i < g.size; i++)
    {
        if(!solution[i])continue;
        covered[i] = true;
        std::vector<int> path = {i};
        std::vector<bool> onPath(g.size);
        onPath[i] = true;
        
        dfs(g,path, onPath, solution, covered);
    }
    for(bool b : covered) if(!b) return false;
    return true;
}

bool getNext(Solution & solution)
{
    for(int i = 0; i < solution.size(); i++)
    {
        solution[i] = !solution[i];
        if(solution[i]) return true;
    }
    return false;
}

std::multimap<int, Solution, std::greater<int>> naiveSolve(Graph & g)
{
    std::multimap<int, Solution, std::greater<int>> result;
    Solution solution(g.size);
    do
    {
        if(checkSolution(g,solution))
        {
            int count = 0;
            for(int i = 0; i < solution.size(); i++)
            {
                if(!solution[i])continue;
                count++;
                std::cout << i << " ";
            }
            std::cout << " - " << count << std::endl;
            result.insert({count, solution});
        }
    } while (getNext(solution));
    
    for(auto pair : result)
    {
        Solution & sol = pair.second;
        std::cout << "Score[" << pair.first << "] ";
        for(int i = 0; i < sol.size(); i++)
        {
            if(sol[i])std::cout << i << " ";
        }
        std::cout << std::endl;
    }
    return result;
}



int main()
{
    
    /*Bipartite g(2, {
        {2,3,4},{3,4,5},
        {0},{0,1},{0,1},{1}
    });
    Graph g2({{1}, {0,2,5}, {1,5}, {4,5}, {3,5,8}, {1,2,3,4,6,7,8,9}, {5}, {5}, {4,5}, {5}});
    Graph g3({{3,4, 6,7}, {5}, })*/

    Graph g4 = Graph::fromEdges({{0,1},{0,2}, {1,2}, {2,3},{2,5},{2,6}, {2,7}, {3, 8}, {3,4}, {4,5}, {5, 6}, {6,7}}, 9);
    Graph g5 = Graph::fromEdges({{0,1},{0,2}, {1,2}, {2,3},{2,5},{2,6}, {2,7}, {3, 8}, {3,4}, {4,5}, {5, 6}, {6,7}, {4,7}}, 10);
    Graph g6 = Graph::fromAdjLists({{5,6,8,13}, {8,9,10,12}, {4,7,11,12}, {6,8,9,10,12,13}}, 14);
    Graph g7 = Graph::fromAdjLists({{5,6,8}, {8,9,10}, {4,7,11}, {6,8,9,10}}, 12);
    Graph g8 = Graph::fromEdges({{0,6},{0,8},{1,8},{1,9},{1,10},{3,6},{3,8},{3,9},{6,8},{6,9},{6,10}}, 11);
    naiveSolve(g8);
}