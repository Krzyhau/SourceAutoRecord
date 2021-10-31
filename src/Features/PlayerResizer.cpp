#include "PlayerResizer.hpp"

#include "Modules/Server.hpp"
#include "Modules/Engine.hpp"
#include "Modules/Console.hpp"
#include "Utils/SDK.hpp"
#include "Command.hpp"

PlayerResizer *playerResizer;

PlayerResizer::PlayerResizer(){
	this->hasLoaded = true;

	PlayerResizer::ResizePlayer({32, 32, 72}, {32, 32, 36}, false);

}

// generate view vectors out of given hull sizes
void PlayerResizer::ResizePlayer(Vector standHullSize, Vector duckHullSize, bool update) {
	sizeFactor = 1;

	//update mins and maxs of hulls
	vectors.m_vHullMin = {-standHullSize.x * 0.5f, -standHullSize.y * 0.5f, 0};
	vectors.m_vHullMax = {standHullSize.x * 0.5f, standHullSize.y * 0.5f, standHullSize.z};

	vectors.m_vDuckHullMin = {-duckHullSize.x * 0.5f, -duckHullSize.y * 0.5f, 0};
	vectors.m_vDuckHullMax = {duckHullSize.x * 0.5f, duckHullSize.y * 0.5f, duckHullSize.z};

	// head size is 1/9th of the standing body size
	float headSize = standHullSize.z / 9.0;

	// update views for both poses
	vectors.m_vView = {0, 0, standHullSize.z - headSize};
	vectors.m_vDuckView = {0, 0, duckHullSize.z - headSize};

	//vectors.m_vObsHullMin = Vector(-10, -10, -10);
	//vectors.m_vObsHullMax = Vector(10, 10, 10);
	//vectors.m_vDeadViewHeight = Vector(0, 0, 14);

	appliedCustomSize = true;

	if(update)UpdateHitboxes();
}

void PlayerResizer::ScalePlayer(float size) {
	PlayerResizer::ResizePlayer(Vector(32, 32, 72) * size, Vector(32, 32, 36) * size);
	sizeFactor = size;
}


// updates player hitbox size. executed in SetSignonState(1)
void PlayerResizer::UpdateHitboxes() {
	if (!sv_cheats.GetBool()) {
		appliedCustomSize = false;
	}
	if (!appliedCustomSize) return;

	//updating global view vectors defying basically anything related to player hull creation
	if (*server->g_pGameRules != nullptr) {

		const int offset_GetViewVectors = 30;
		CViewVectors *vec = Memory::VMT<CViewVectors *(__rescall *)(void *thisptr)>(*server->g_pGameRules, offset_GetViewVectors)(*server->g_pGameRules);

		vec->m_vView = vectors.m_vView;
		vec->m_vHullMin = vectors.m_vHullMin;
		vec->m_vHullMax = vectors.m_vHullMax;
		vec->m_vDuckHullMin = vectors.m_vDuckHullMin;
		vec->m_vDuckHullMax = vectors.m_vDuckHullMax;
		vec->m_vDuckView = vectors.m_vDuckView;
		vec->m_vObsHullMin = vectors.m_vObsHullMin;
		vec->m_vObsHullMax = vectors.m_vObsHullMax;
		vec->m_vDeadViewHeight = vectors.m_vDeadViewHeight;
	}

	// updating hull variables stored in player data
	void *player = server->GetPlayer(1);
	if (player) {
		void **pplocaldata = reinterpret_cast<void **>((uintptr_t)player + Offsets::m_Local);

		const int offset_m_CachedStandHullMinAttempt = 268;
		const int offset_m_bAttemptHullResize = 386;

		// cache the new cull size so that the game can deal with properly resizing and fitting them in the space.
		*reinterpret_cast<Vector *>((uintptr_t)pplocaldata + offset_m_CachedStandHullMinAttempt) = vectors.m_vHullMin;
		*reinterpret_cast<Vector *>((uintptr_t)pplocaldata + offset_m_CachedStandHullMinAttempt + 12) = vectors.m_vHullMax;
		*reinterpret_cast<Vector *>((uintptr_t)pplocaldata + offset_m_CachedStandHullMinAttempt + 24) = vectors.m_vDuckHullMin;
		*reinterpret_cast<Vector *>((uintptr_t)pplocaldata + offset_m_CachedStandHullMinAttempt + 36) = vectors.m_vDuckHullMax;

		*reinterpret_cast<bool*>((uintptr_t)pplocaldata + offset_m_bAttemptHullResize) = true;
	}
}

void PlayerResizer::OverrideMovement(CMoveData *move, Vector oldpos) {
	if (!sv_cheats.GetBool()) {
		sizeFactor = 1;
	}
	if (sizeFactor <= 1) {
		Vector moveDist = move->m_vecAbsOrigin - oldpos;
		if (moveDist.Length() < move->m_vecVelocity.Length() * 1.01) {
			move->m_vecAbsOrigin = oldpos + moveDist * sizeFactor;
		}
	}
}




CON_COMMAND(sar_resize_player, "sar_resize_player <width> <standing height> <duck height> - sets the size of standing and ducking hitbox.\n") {
	if (engine->demoplayer->IsPlaying()) {
		return;
	}
	if (!sv_cheats.GetBool()) {
		return console->Print("Cannot resize player without sv_cheats set to 1.\n");
	}

	if (args.ArgC() != 4) {
		return console->Print(sar_resize_player.ThisPtr()->m_pszHelpString);
	}

	float values[3];
	for (int i = 0; i < 3; i++) {
		values[i] = std::atof(args[i + 1]);
		if (values[i] <= 0) return console->Print("Incorrect size given.\n");
	}
	playerResizer->ResizePlayer({values[0], values[0], values[1]}, {values[0], values[0], values[2]}); 
}

CON_COMMAND(sar_scale_player, "sar_scale_player <scale> - modifies hitbox and players parameters based on given scale.\n") {
	if (engine->demoplayer->IsPlaying()) {
		return;
	}
	if (!sv_cheats.GetBool()) {
		return console->Print("Cannot scale player without sv_cheats set to 1.\n");
	}

	if (args.ArgC() != 2) {
		return console->Print(sar_resize_player.ThisPtr()->m_pszHelpString);
	}

	float size = std::atof(args[1]);
	if (size <= 0) return console->Print("Incorrect size given");

	playerResizer->ScalePlayer(size);
}