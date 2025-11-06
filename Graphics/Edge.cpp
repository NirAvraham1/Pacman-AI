#include "Edge.h"
#include "glut.h"


Edge::Edge()
{
	pn1 = nullptr;
	pn2 = nullptr;
}

Edge::Edge(Node* p1, Node* p2, double c)
{
	pn1 = p1;
	pn2 = p2;
	cost = c;
}

void Edge::Show()
{
	glColor3d(0, 0, 0);
	glBegin(GL_LINES);
	glVertex2d(pn1->getX(), pn1->getY());
	glVertex2d(pn2->getX(), pn2->getY());
	glEnd();
}
