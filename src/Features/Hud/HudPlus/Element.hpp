#pragma once

#include "Length.hpp"

#include <unordered_set>

namespace HudPlus {
	class Element {
	public:
		virtual Vector GetLocalPosition();
		virtual Vector GetAbsolutePosition();
		virtual Vector GetSize();
		virtual Bounds GetLocalBoundaries();
		virtual Bounds GetAbsoluteBoundaries();
		virtual Vector GetMinSize();
		virtual Vector GetMaxSize();
		
		Element* GetParent();

		void SetOrigin(std::string x, std::string y);
		void SetPivot(std::string x, std::string y);
		void SetSize(std::string x, std::string y);

		Position GetRawOrigin() { return origin; }
		Position GetRawPivot() { return pivot; }
		Size GetRawSize() { return size; }

		bool IsUsingMaxSize();
		bool IsUsingMinSize();

		void AddChild(Element *element);
		void RemoveChild(Element *element);
		void Clear();

		Color GetColor();
		void SetColor(Color c);
		void SetColor(std::string cstr);

		void SetRelativeSibling(Element *sibling);
		void Draw();
	private:
		Position origin;
		Position pivot;
		Size size;
		Element* parent;
		Element* relativeSibling;

		std::unordered_set<Element *> children;

		Color color;
	};
}