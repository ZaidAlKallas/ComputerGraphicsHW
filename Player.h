#pragma once
#include "utilities.h"
#include "sound.h"
#include <iostream>
#include "math3d.h"
#include <cmath>
#include <string>

class Player {
	const float JUMP_HEIGHT = 1.5f;
	const float PLAYER_BASE_Y = 1.9f;
	const float LANE_WIDTH = 2.0f;
	const int MAX_LIVES = 3;

	int Lane = 0; // -1 (left), 0 (center), 1 (right)
	float goToLane = 0; // Target X position for lane change
	int Lives = 3; // Number of lives the player has
	int Score = 0; // Player's score based on collected coins

	bool isMoved = false; // Flag to track if the player has moved left or right
	float jumpY = 0.0f;
	float jumpVelocity = 0.0f;
	bool jumpKeyDown = false;
	bool crouching = false;
	bool drawingShadow = false;

	int isGettingHit = 120; // 120 frames of invincibility after getting hit

	M3DMatrix44f shadowMat;        // the matrix that flattens shapes on the ground
	M3DVector4f vPlaneEquation;    // the ground: A, B, C, D

	void Draw_Player_Without_Shadow() const {
		float rotation = 3 * sin(angle * 0.2);

		glPushMatrix();
		glTranslatef(goToLane, PLAYER_BASE_Y + jumpY + (crouching ? -0.7f : 0.0f), 0.0f);
		if (crouching)
			glScalef(1.0f, 0.65f, 1.0f);

		if (isGettingHit < 120) {
			// Make the player blink and transparent when hit
			if (isGettingHit % 20 < 10)
				glBlendFunc(GL_ONE, GL_ONE);
			glEnable(GL_BLEND);
		}

		// Head
		glTranslated(0, -0.5, 0);
		if (drawingShadow) setColor(BLACK); else setColor(HUMAN_SKIN);
		DrawSphere(0.2);
		if (drawingShadow) setColor(BLACK); else setColor(BROWN);
		glTranslated(0, 0.13, 0);
		Draw_Cubic(0.39, 0.15, 0.4);
		// Body
		glTranslated(0, -0.6, 0);
		glScaled(0.2, 0.6, 0.02);
		glRotatef(4, 1.0f, 0.0f, 0.0f);
		if (drawingShadow) setColor(BLACK); else setColor(ORANGE);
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
		if (drawingShadow) setColor(BLACK); else setColor(DARKBLUE);
		glTranslated(-5.8, -0.9, 0);
		glRotated(2 * rotation, 1.0f, 0.0f, 0.0f); // Rotate
		Draw_Cubic(2.5, 1, 2);
		glTranslated(2.9, 0, 0);
		glRotated(-2 * rotation, 1.0f, 0.0f, 0.0f); // Rotate
		Draw_Cubic(2.5, 1, 2);

		glPopMatrix();
	}

public:
	void Reset() {
		Lane = 0;
		goToLane = 0.0f;
		Lives = MAX_LIVES;
		Score = 0;
		jumpY = 0.0f;
		jumpVelocity = 0.0f;
		jumpKeyDown = false;
		crouching = false;
		isMoved = false;
		drawingShadow = false;
		isGettingHit = 120;
	}
	void MoveLeft() {
		if (Lane > -1) {
			Lane--;
			playSound(SFX_LANE);
		}
	}
	void MoveRight() {
		if (Lane < 1) {
			Lane++;
			playSound(SFX_LANE);
		}
	}

	void DecreaseLives() {
		if (Lives > 0 && isGettingHit >= 120) {
			Lives--;
			isGettingHit = 0;
			if (Lives > 0) playSound(SFX_HIT);
		}
	}

	void IncreaseScore() {
		Score++;
	}

	void Update() {
		const float targetLaneX = Lane * LANE_WIDTH;

		if (isGettingHit < 120) isGettingHit += 2;

		if (Lives == 0)
		{
			return;
		}

		if (fabsf(goToLane - targetLaneX) > 0.01f) {
			if (goToLane < targetLaneX)
				goToLane += 0.2f;
			else
				goToLane -= 0.2f;
		}
		goToLane = roundf(goToLane * 10.0f) / 10.0f;

		if ((keys['A'] || keys[VK_LEFT]) && !isMoved) {
			MoveLeft();
			isMoved = true;
		}
		if ((keys['D'] || keys[VK_RIGHT]) && !isMoved) {
			MoveRight();
			isMoved = true;
		}
		else if (!keys['A'] && !keys['D'] && !keys[VK_LEFT] && !keys[VK_RIGHT]) {
			isMoved = false;
		}

		if ((keys[VK_SPACE] || keys['W'] || keys[VK_UP]) && !jumpKeyDown && jumpY <= 0.0f) {
			jumpVelocity = 0.18f;
			playSound(SFX_JUMP);
		}
		jumpKeyDown = keys[VK_SPACE] || keys['W'] || keys[VK_UP];

		jumpY += jumpVelocity;
		jumpVelocity -= 0.011f;
		if (jumpY <= 0.0f) {
			jumpY = 0.0f;
			jumpVelocity = 0.0f;
		}

		bool nowCrouching = keys['S'] || keys[VK_DOWN];
		if (nowCrouching && !crouching) {
			playSound(SFX_SLIDE);
		}
		crouching = nowCrouching;
	}

	void Draw_Player(const GLfloat lightPos[4]) {
		M3DVector3f points[3] = { { -30.0f, 0.0f, -20.0f },{ -30.0f, 0.0f, 20.0f },{ 40.0f, 0.0f, 20.0f } };
		m3dGetPlaneEquation(vPlaneEquation, points[0], points[1], points[2]);
		m3dMakePlanarShadowMatrix(shadowMat, vPlaneEquation, lightPos);

		if (Lives == 0)
		{
			glRotated(-90, 1, 0, 0);
			glTranslated(0, 0, 0.1);
		}

		glDisable(GL_LIGHTING);
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glEnable(GL_POLYGON_OFFSET_FILL);
		glPolygonOffset(-1.0f, -1.0f);
		glPushMatrix();
		glMultMatrixf((GLfloat*)shadowMat);
		drawingShadow = true;
		Draw_Player_Without_Shadow();
		drawingShadow = false;
		glPopMatrix();
		glDisable(GL_POLYGON_OFFSET_FILL);
		glDisable(GL_BLEND);

		glEnable(GL_LIGHTING);
		Draw_Player_Without_Shadow();

		if (Lives == 0)
		{
			glRotated(90, 1, 0, 0);
			glTranslated(0, 0, -0.1);
		}
	}

	float GetX() const { return goToLane; }
	float GetLives() const { return Lives; }
	float GetJumpY() const { return jumpY; }
	bool IsCrouching() const { return crouching; }

	void Draw_UI() const {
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

		char* scoreText = new char[20];
		sprintf_s(scoreText, 20, "Score: %d", Score);
		DrawText2D(350, 440, scoreText, 1.0f, 0.84f, 0.0f); // Gold text near top-left
		for (int i = 0; i < Score; i++)
		{
			DrawSquare();
			glTranslated(1.5, 0, 0);
		}
		glPopMatrix();
	}

};