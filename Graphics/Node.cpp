#include "Node.h"
#include "glut.h"

Node::Node(double xx, double yy)
{
	x = xx;
	y = yy;
	color = WHITE;
	g = MAX_G;
	parent = nullptr;
}

void Node::Show()
{
	switch (color)
	{
	case WHITE:
		glColor3d(1, 1, 1);
		break;
	case BLACK:
		glColor3d(0, 0, 0);
		break;
	case GRAY:
		glColor3d(0, 1, 0);
		break;
	case PATH:
		glColor3d(1, 0, 1);
		break;
	case START:
		glColor3d(0.3, 0.5, 1);
		break;
	case TARGET:
	case WHITE_TARGET:
	case GRAY_TARGET:
		glColor3d(1, 0, 0);
		break;

	}
	glBegin(GL_POLYGON);
	glVertex2d(x - 0.4, y);
	glVertex2d(x, y + 0.4);
	glVertex2d(x + 0.4, y);
	glVertex2d(x, y - 0.4);
	glEnd();
	glColor3d(0, 0, 0);
	glBegin(GL_LINE_LOOP);
	glVertex2d(x - 0.4, y);
	glVertex2d(x, y + 0.4);
	glVertex2d(x + 0.4, y);
	glVertex2d(x, y - 0.4);
	glEnd();
}
