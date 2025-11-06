#pragma once
#include <vector>
#include "Definitions.h"

using namespace std;

class Edge;
class Node
{
private:
	double x, y;
	int color; 
	double g; // distance from start point as sum of costs along the path (so far)
	Node* parent;
	vector<Edge*> outgoing;
public:
	Node(double xx, double yy);
	double getG() { return g; }
	void setG(double value) { g = value; }
	void Show();
	double getX() { return x; }
	double getY() { return y; }
	void AddOutgoingEdge(Edge* p) { outgoing.push_back(p); }
	void setColor(int c) { color = c; }
	int getColor() { return color; }
	vector<Edge*> getOutgoing() { return outgoing; }
	void setParent(Node* p) { parent = p; }
	Node* getParent() { return parent; }
};

