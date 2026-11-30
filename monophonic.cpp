#include <iostream>
#include <vector>
#include <algorithm>
#include <set>
#include <map>
#include <functional>
#include <climits>
#include <random>
#include <queue>

using Solution = std::vector<bool>;

bool getNext(Solution & solution)
{
    for(int i = 0; i < solution.size(); i++)
    {
        solution[i] = !solution[i];
        if(solution[i]) return true;
    }
    return false;
}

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
    using Graph::Graph; 
    int p = 0;

    static Bipartite fromEdges(const std::vector<std::pair<int,int>>& list, int p, int n)
    {
        Bipartite g(n);
        g.p = p;
        for(auto edge : list)
            g.addEdge(edge.first, edge.second);
        return g;                               
    }
};

bool isConnected(const Graph& g)
{
    if (g.size == 0) return true;
    std::vector<bool> seen(g.size);
    std::queue<int> q;
    q.push(0); seen[0] = true;
    int count = 1;
    while (!q.empty())
    {
        int v = q.front(); q.pop();
        for (int u : g.edges[v])
            if (!seen[u]) { seen[u] = true; count++; q.push(u); }
    }
    return count == g.size;
}

// A = vertices 0..sizeA-1, B = sizeA..sizeA+sizeB-1
// each A-B pair becomes an edge with probability edgeProb; retries until connected
Bipartite randomBipartite(int sizeA, int sizeB, double edgeProb, std::mt19937& rng)
{
    std::bernoulli_distribution coin(edgeProb);
    for (int attempt = 0; attempt < 20000; attempt++)
    {
        Bipartite g(sizeA + sizeB);
        g.p = sizeA;
        for (int a = 0; a < sizeA; a++)
            for (int b = sizeA; b < sizeA + sizeB; b++)
                if (coin(rng)) g.addEdge(a, b);
        if (isConnected(g)) return g;
    }
    throw std::runtime_error("no connected graph found, raise edgeProb");
}

void printGraph(const Bipartite& g)
{
    std::cout << "p=" << g.p << " n=" << g.size << " edges:";
    for (int a = 0; a < g.p; a++)
        for (int b : g.edges[a]) std::cout << " {" << a << "," << b << "}";
    std::cout << "\n";
}

void dfs(const Graph & g, std::vector<int>& path, std::vector<bool>& onPath, // OPRAVA: const Graph&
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


bool checkSolution(const Graph & g, const Solution & solution)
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

struct Search {
    const Bipartite& G;
    const std::vector<std::vector<int>>& classes;
    Solution current;
    Solution best;
    int bestSize = INT_MAX;
};

void smartSolveRec( Search& search,
                        int budget,
                        size_t cursor,
                        int currentSize)
{
    if(currentSize >= search.bestSize) return;
    if(cursor == search.classes.size())
    {
        if(checkSolution(search.G, search.current))
        {
            search.bestSize = currentSize;
            search.best = search.current;
        }
        return;
    }

    const auto& currClass = search.classes[cursor];
    int maxToTake = std::min<int>(budget, currClass.size());

    smartSolveRec(search, budget, cursor + 1, currentSize); //take 0
    for(int take = 1; take <= maxToTake; take++)
    {
        search.current[currClass[take - 1]] = true;
        smartSolveRec(search, budget - take, cursor + 1, currentSize + take);
    }
    for(int i = 0; i < maxToTake; i++)
        search.current[currClass[i]] = false;
}

Solution smartSolve(const Bipartite& G)
{
    Solution solutionA(G.p);
    Solution solutionB(G.size - G.p);
    std::vector<bool> isLeaf(G.size); //these will always be in S_opt
    std::vector<bool> isLeafNeighbor(G.size); // these will never be in S_opt

    //mark all leafs and leaf neighbors
    for(int i = 0; i < G.size; i++)
    {
        if(G.edges[i].size() == 1)
        {
            isLeaf[i] = true;
            int neighbor = *G.edges[i].begin();
            if(G.edges[neighbor].size() != 1)
                isLeafNeighbor[neighbor] = true;
        }
    }

    //find twins
    //       subset of A    subset of B
    std::map<std::set<int>,std::set<int>> classesMap;
    for(int i = G.p; i < G.size; i++)
    {
        classesMap[G.edges[i]].insert(i);
    }
    //std::cout << "nClasses=" << classesMap.size() << " ";

    std::vector<std::vector<int>> classes;
    for (const auto& [nbrs, members] : classesMap) {
        int b = *members.begin();
        if (isLeaf[b] || isLeafNeighbor[b]) continue;
        classes.emplace_back(members.begin(), members.end());
    }

    Search search{G, classes};

    int toMarkA = 0;
    for (int i = 0; i < G.p; i++)
        if (!isLeaf[i] && !isLeafNeighbor[i]) toMarkA++;


    do
    {
        //check sol A
        bool skip = false;
        int markedNonLeafA = 0;
        for(int i = 0; i < solutionA.size(); i++)
        {
            if(!solutionA[i] && isLeaf[i]
            ||  solutionA[i] && isLeafNeighbor[i]) 
            {
                skip = true;
                break;
            }
            if(solutionA[i] && !isLeaf[i]) markedNonLeafA++;
        }
        int budget = toMarkA - markedNonLeafA;
        if(skip || budget < 0)continue;

        search.current = solutionA;
        search.current.resize(G.size, false);
        for(int i = G.p; i < G.size; i++)
        {
            if(isLeaf[i]) search.current[i] = true;
        }
        int currentSize = 
            std::count(search.current.begin(), search.current.end(), true);
        smartSolveRec(search, budget, 0, currentSize);
    }
    while(getNext(solutionA));

    return search.best;


    /*for(auto pair : result)
    {
        Solution & sol = pair.second;
        std::cout << "Score[" << pair.first << "] ";
        for(int i = 0; i < sol.size(); i++)
        {
            if(sol[i])std::cout << i << " ";
        }
        std::cout << std::endl;
    }*/
}




std::multimap<int, Solution, std::greater<int>> naiveSolve(const Graph & g)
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
                //std::cout << i << " ";
            }
            //std::cout << " - " << count << std::endl;
            result.insert({count, solution});
        }
    } while (getNext(solution));

    /*for(auto pair : result)
    {
        Solution & sol = pair.second;
        std::cout << "Score[" << pair.first << "] ";
        for(int i = 0; i < sol.size(); i++)
        {
            if(sol[i])std::cout << i << " ";
        }
        std::cout << std::endl;
    }*/
    return result;
}



int main()
{

    std::mt19937 rng(43);                      // fixed seed: failures are reproducible
    for (int t = 0; t < 1000; t++)
    {
        int a = 1 + rng() % 4;                 // |A| in 1..4
        int b = 1 + rng() % 8;                 // |B| in 1..8
        double prob = 0.3 + 0.6 * (rng() % 100) / 100.0;
        Bipartite g = randomBipartite(a, b, prob, rng);

        auto naive = naiveSolve(g);
        auto smart = smartSolve(g);
        int naiveBest = naive.rbegin()->first; // greater<int>: smallest is at the end
        int smartBest = std::count(smart.begin(), smart.end(), true);
        

        if (naiveBest != smartBest || !checkSolution(g,smart) || !checkSolution(g, naive.begin()->second))
        {
            std::cout << "MISMATCH naive=" << naiveBest << " smart=" << smartBest << "\n";
            printGraph(g);
            return 1;
        }
    }
    std::cout << "all tests passed\n";
    return 0;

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