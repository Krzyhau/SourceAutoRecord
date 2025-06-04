#include "Hud.hpp"
#include "Modules/Surface.hpp"

#include <map>
#include <optional>
#include <vector>


struct TextComponent {
	std::optional<Color> color;
	std::string text;
};

struct TextLine {
	bool draw = true;
	std::optional<Color> defaultColor;
	std::vector<TextComponent> components;
};

static std::map<long, TextLine> sar_hud_text_vals;
HUD_ELEMENT2_NO_DISABLE(text, HudType_InGame | HudType_Paused | HudType_Menu | HudType_LoadingScreen) {
	for (auto const &t : sar_hud_text_vals) {
		auto const &textLine = t.second;

		if (!textLine.draw || textLine.components.size() == 0) {
			continue;
		}

		int x = ctx->xPadding;
		int y = ctx->yPadding + ctx->elements * (ctx->fontSize + ctx->spacing);

		int width = 0;
		for (auto &c : textLine.components) {
			Color color = c.color.value_or(textLine.defaultColor.value_or(ctx->textColor));
			surface->DrawTxt(ctx->font, x + width, y, color, "%s", c.text.c_str());

			int componentWidth = surface->GetFontLength(ctx->font, "%s", c.text.c_str());
			width += componentWidth;
		}

		ctx->maxWidth = std::max(ctx->maxWidth, width);
		++ctx->elements;
	}
}

long parseIdx(const char *idxStr) {
	char *end;
	long idx = std::strtol(idxStr, &end, 10);
	if (*end != 0 || end == idxStr) {
		return -1;
	}
	return idx;
}

CON_COMMAND_F(sar_hud_set_text, "sar_hud_set_text <id> <text>... - sets and shows the nth text value in the HUD\n", FCVAR_DONTRECORD) {
	if (args.ArgC() < 3) {
		console->Print(sar_hud_set_text.ThisPtr()->m_pszHelpString);
		return;
	}

	long idx = parseIdx(args[1]);
	if (idx == -1) {
		console->Print(sar_hud_set_text.ThisPtr()->m_pszHelpString);
		return;
	}

	const char *txt = Utils::ArgContinuation(args, 2);

	std::optional<Color> curColor;
	std::string component = "";

	std::vector<TextComponent> components;

	while (*txt) {
		if (*txt == '#') {
			++txt;

			if (*txt == '#') {
				component += '#';
				++txt;
				continue;
			}

			unsigned r, g, b;
			int end = -1;
			if (sscanf(txt, "%2x%2x%2x%n", &r, &g, &b, &end) == 3 && end == 6) {
				txt += 6;
				if (!curColor || curColor->r != r || curColor->g != g || curColor->b != b) {
					components.push_back({curColor, component});
					curColor = Color{(uint8_t)r, (uint8_t)g, (uint8_t)b, 255};
					component = "";
				}
			}
			else if (*txt == 'r') {
				txt++;
				components.push_back({curColor, component});
				curColor.reset();
				component = "";
			}
			else {
				component += '#';
			}
			continue;
		}
		component += *txt;
		++txt;
	}

	if (component.size() != 0) {
		components.push_back({curColor, component});
	}

	sar_hud_text_vals[idx].components = components;
}

CON_COMMAND_F(sar_hud_set_text_color, "sar_hud_set_text_color <id> [color] - sets the color of the nth text value in the HUD. Reset by not giving color.\n", FCVAR_DONTRECORD) {
	if (args.ArgC() < 2 || args.ArgC() > 3) {
		console->Print(sar_hud_set_text_color.ThisPtr()->m_pszHelpString);
		return;
	}

	long idx = parseIdx(args[1]);
	if (idx == -1) {
		console->Print(sar_hud_set_text_color.ThisPtr()->m_pszHelpString);
		return;
	}

	if (args.ArgC() == 2) {
		sar_hud_text_vals[idx].defaultColor.reset();
	} else {
		auto col = Utils::GetColor(args[2]);
		if (!col) return console->Print("Invalid color string '%s'\n", args[2]);
		sar_hud_text_vals[idx].defaultColor = *col;
	}
}

CON_COMMAND_F(sar_hud_hide_text, "sar_hud_hide_text <id|all> - hides the nth text value in the HUD\n", FCVAR_DONTRECORD) {
	if (args.ArgC() < 2) {
		console->Print(sar_hud_hide_text.ThisPtr()->m_pszHelpString);
		return;
	}

	if (!strcmp(args[1], "all")) {
		for (auto &t : sar_hud_text_vals) {
			t.second.draw = false;
		}
		return;
	}

	long idx = parseIdx(args[1]);
	if (idx == -1) {
		console->Print(sar_hud_hide_text.ThisPtr()->m_pszHelpString);
		return;
	}

	sar_hud_text_vals[idx].draw = false;
}

CON_COMMAND_F(sar_hud_show_text, "sar_hud_show_text <id|all> - shows the nth text value in the HUD\n", FCVAR_DONTRECORD) {
	if (args.ArgC() < 2) {
		console->Print(sar_hud_show_text.ThisPtr()->m_pszHelpString);
		return;
	}

	if (!strcmp(args[1], "all")) {
		for (auto &t : sar_hud_text_vals) {
			t.second.draw = true;
		}
		return;
	}

	long idx = parseIdx(args[1]);
	if (idx == -1) {
		console->Print(sar_hud_show_text.ThisPtr()->m_pszHelpString);
		return;
	}

	sar_hud_text_vals[idx].draw = true;
}

CON_COMMAND_F(sar_hud_toggle_text, "sar_hud_toggle_text <id> - toggles the nth text value in the HUD\n", FCVAR_DONTRECORD) {
	if (args.ArgC() < 2) {
		console->Print(sar_hud_toggle_text.ThisPtr()->m_pszHelpString);
		return;
	}

	long idx = parseIdx(args[1]);
	if (idx == -1) {
		console->Print(sar_hud_toggle_text.ThisPtr()->m_pszHelpString);
		return;
	}

	sar_hud_text_vals[idx].draw = !sar_hud_text_vals[idx].draw;
}