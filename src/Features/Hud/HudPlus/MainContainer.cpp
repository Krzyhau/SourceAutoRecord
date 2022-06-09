#include "MainContainer.hpp"

#include "Modules/Engine.hpp"

namespace HudPlus {
	Vector MainContainer::GetAbsolutePosition() {
		return Vector(0,0);
	}
	Vector MainContainer::GetLocalPosition() {
		return Vector{0,0};
	}
	Vector MainContainer::GetSize() {
		int xScreen, yScreen;
		engine->GetScreenSize(nullptr, xScreen, yScreen);
		return Vector{xScreen, yScreen};
	}

	Vector MainContainer::GetMinSize() {
		return GetSize();
	}

	Vector MainContainer::GetMaxSize() {
		return GetSize();
	}


}  // namespace HudPlus