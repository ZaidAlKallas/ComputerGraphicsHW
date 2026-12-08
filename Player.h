#pragma once
#include "utilities.h"
#include <iostream>

class Player {
public:
	const float WIDTH = 0.5f;
	const float HEIGHT = 1.0f;
	const float DEPTH = 0.5f;
	const float JUMP_HEIGHT = 1.5f;
	const int MAX_LIVES = 3;

	int Lane = 0; // -1 (left), 0 (center), 1 (right)
	float goToLane = 0; // Target X position for lane change
	int Lives = 3; // Number of lives the player has
	int Score = 5; // Player's score based on collected coins

	bool isMoved = false; // Flag to track if the player has moved left or right

	void Reset() {
		Lane = 0;
		Lives = MAX_LIVES;
		Score = 0;
	}
	void MoveLeft() {
		if (Lane > -1) {
			Lane--;
		}
	}
	void MoveRight() {
		if (Lane < 1) {
			Lane++;
		}
	}

	void Draw_Player() {
		float rotation = 3 * sin(angle * 0.2);
		if (goToLane != Lane * 2) {
			if (goToLane >= Lane * 2) {
				goToLane -= 0.1;
			}
			else if (goToLane <= Lane * 2) {
				goToLane += 0.1;
			}
		}
		goToLane = roundf(goToLane * 10) / 10; // Round to one decimal place

		glPushMatrix();
		glEnable(GL_LIGHTING);

		// Head
		glTranslated(goToLane, -0.5, 0);
		setColor(HUMAN_SKIN);
		DrawSphere(0.2);
		setColor(BROWN);
		glTranslated(0, 0.13, 0);
		Draw_Cubic(0.39, 0.15, 0.4);
		// Body
		glTranslated(0, -0.6, 0);
		glScaled(0.2, 0.6, 0.02);
		glRotatef(4, 1.0f, 0.0f, 0.0f);
		setColor(ORANGE);
		Draw_Cubic(2, 1, 3);
		// Left Arm
		glTranslated(-1.35, -0.1, 0);
		glScaled(0.3, 1, 1);
		glRotated(rotation, 1.0f, 0.0f, 0.0f); // Rotate
		Draw_Cubic(2.5, 1, 2);
		// Right Arm
		glTranslated(9, 0, 0);
		glRotated(-2 * rotation, 1.0f, 0.0f, 0.0f); // Rotate
		Draw_Cubic(2.5, 1, 2);
		// Legs
		setColor(DARKBLUE);
		glTranslated(-5.8, -0.9, 0);
		glRotated(2 * rotation, 1.0f, 0.0f, 0.0f); // Rotate
		Draw_Cubic(2.5, 1, 2);
		glTranslated(2.9, 0, 0);
		glRotated(-2 * rotation, 1.0f, 0.0f, 0.0f); // Rotate
		Draw_Cubic(2.5, 1, 2);

		glPopMatrix();
		if (keys['A'] && !isMoved) {
			MoveLeft();
			isMoved = true;
		}
		if (keys['D'] && !isMoved) {
			MoveRight();
			isMoved = true;
		}
		else if (!keys['A'] && !keys['D']) {
			isMoved = false;
		}
	}

	void Draw_UI() {
		glPushMatrix();
		setColor(RED);
		glTranslated(-2.4, 1.8, 0);
		glScaled(0.2, 0.2, 0.2);
		for (int i = 0; i < Lives; i++)
		{
			DrawSquare();
			glTranslated(1.5, 0, 0);
		}
		glPopMatrix();

		glPushMatrix();
		setColor(GOLD);
		glTranslated(1.4, 1.8, 0);
		glScaled(0.2, 0.2, 0.2);
		for (int i = 0; i < Score; i++)
		{
			DrawSquare();
			glTranslated(1.5, 0, 0);
		}
		glPopMatrix();
	}

};