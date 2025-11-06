#include "AStar.h"
#include "Edge.h"
#include <queue>
#include <cmath>
#include <unordered_set>
#include <algorithm>

double Heuristic(Node* a, Node* b)
{
    // מרחק אוקלידי
    return sqrt(pow(a->getX() - b->getX(), 2) + pow(a->getY() - b->getY(), 2));
}

struct CompareF
{
    bool operator()(std::pair<Node*, double> a, std::pair<Node*, double> b)
    {
        return a.second > b.second; // השוואה לפי f
    }
};

std::vector<Node*> ReconstructPath(Node* current)
{
    std::vector<Node*> path;
    while (current != nullptr)
    {
        path.push_back(current);
        current = current->getParent();
    }
    std::reverse(path.begin(), path.end());
    return path;
}

std::vector<Node*> AStar(Node* start, Node* goal)
{
    // איפוס ערכים
    start->setG(0);
    start->setParent(nullptr);

    std::priority_queue<
        std::pair<Node*, double>,
        std::vector<std::pair<Node*, double>>,
        CompareF> openSet;

    openSet.push({ start, Heuristic(start, goal) });

    std::unordered_set<Node*> closedSet;

    while (!openSet.empty())
    {
        Node* current = openSet.top().first;
        openSet.pop();

        if (current == goal)
        {
            return ReconstructPath(current);
        }

        closedSet.insert(current);

        for (auto edge : current->getOutgoing())
        {
            Node* neighbor = edge->getNode2();
            if (closedSet.find(neighbor) != closedSet.end())
                continue;

            double tentative_g = current->getG() + edge->getCost();

            if (tentative_g < neighbor->getG())
            {
                neighbor->setParent(current);
                neighbor->setG(tentative_g);

                double f = tentative_g + Heuristic(neighbor, goal);
                openSet.push({ neighbor, f });
            }
        }
    }

    return {}; // אם אין פתרון
}
