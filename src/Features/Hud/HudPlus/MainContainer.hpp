#pragma once

#include "Element.hpp"

static HudPlus::MainContainer* g_mainHudPlusContainer;

namespace HudPlus {
	class MainContainer : public Element {
		virtual Vector GetAbsolutePosition();
		virtual Vector GetLocalPosition();
		virtual Vector GetSize();
		virtual Vector GetMinSize();
		virtual Vector GetMaxSize();
	};

	static MainContainer* GetMainContainer() {
		return g_mainHudPlusContainer;
	}
}