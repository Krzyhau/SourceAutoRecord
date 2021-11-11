#pragma once
#include "Feature.hpp"
#include "Utils/SDK.hpp"

class PlayerResizer : public Feature {
private:
	CViewVectors vectors;
	bool appliedCustomSize = false;
	float sizeFactor = 1;
	float oldGravity;

public:
	CViewVectors * g_defaultViewVectors;
public:
	PlayerResizer();
	void ResizePlayer(Vector standHullSize, Vector duckHullSize, bool update = true);
	void ScalePlayer(float size);
	void UpdateHitboxes();
	void OverrideMovement(CMoveData *move, Vector oldpos);
};

extern PlayerResizer *playerResizer;
