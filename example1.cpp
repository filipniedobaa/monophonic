#include <iostream>
#include <vector>
#include <algorithm>

struct Solution
{
    std::vector<int> a;
    std::vector<int> b;
};
struct Graph
{
    std::vector<std::vector<int>> a;
    std::vector<std::vector<int>> b;
};

bool getNext(std::vector<int> & labels, const int k)
{
    for(int i = 0; i < labels.size(); i++)
    {
        ++labels[i] %= k + 2;
        if(labels[i] != 0) return true; 
    }
    return false;
}

bool checkSolution(const Graph & g, const Solution & solution, const int k)
{
    for(int i = 0; i < 2; i++)
    {
        auto partite = (i == 0) ? g.a : g.b;
        auto partiteSol = (i == 0) ? solution.a : solution.b;
        auto otherSol = (i == 0) ? solution.b : solution.a;

        for(int v = 0; v < partite.size(); v++)
        {
            if(partiteSol[v] >= k) continue;
            int ANv = 0;
            int ANvSize = 0;
            for(int neigh : partite[v])
            {
                if(otherSol[neigh] == 0) continue;
                ANv += otherSol[neigh];
                ANvSize++;
            }
            if(ANv + partiteSol[v] < ANvSize + k) return false;
        }
    }
    return true;
}

void naiveSolve(const Graph & g, const int k)
{
    std::vector<int> labels(g.a.size() + g.b.size());
    do
    {
        
    } while (getNext(labels, k));
    
}

//f(N[v]) ≥ k + |AN(v)|,
void solve(const Graph & g, Solution & bestSolution, const int k)
{
    std::vector<int> aLables(g.a.size());
    do
    {
        int total = 0;
        for(int x : aLables) {total += x; std::cout << x << " ";}
        std::cout << "  ";
        std::vector<int> bLables(g.b.size());
        for(int i = 0; i < g.b.size(); i++)
        {
            int ANv = 0;
            int ANvSize = 0;
            for(int neigh : g.b[i])
            {
                if(aLables[neigh] == 0) continue;
                ANv += aLables[neigh];
                ANvSize++;
            }
            //std::cout << "[" << ANv << "," << ANvSize << "] ";
            bLables[i] = std::max(0,k + ANvSize - ANv);
            std::cout << bLables[i] << " ";
            total += bLables[i];
        }


        std::cout << " - " << total << "  ";

        bool correct = true;
        for(int i = 0; i < g.a.size(); i++)
        {
            if(aLables[i] >= k) continue;
            std::cout << "|";
            int ANv = 0;
            int ANvSize = 0;
            for(int neigh : g.a[i])
            {
                if(bLables[neigh] == 0) continue;
                ANv += bLables[neigh];
                ANvSize++;
            }
            if(ANv + aLables[i] < ANvSize + k) {correct = false; break;}
        }
        std::cout << " " << (correct ? "CORRECT" : "BAD") << " " << checkSolution(g,{aLables,bLables},k) << std::endl;
    } while (getNext(aLables, k));


}



int main()
{
    Solution bestSol = {{INT32_MAX, INT32_MAX},
                        {INT32_MAX, INT32_MAX, INT32_MAX, INT32_MAX}};
    Graph g = {{{0,1,2}, {1,2,3}},
                {{0}, {0, 1}, {0,1}, {1}}};

    solve(g, bestSol, 2);
}