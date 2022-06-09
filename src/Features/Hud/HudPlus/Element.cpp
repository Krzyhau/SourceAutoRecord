#include "Element.hpp"

#include "Utils.hpp"
#include "Length.hpp"

namespace HudPlus {
	Vector Element::GetAbsolutePosition() {
		return GetLocalPosition() + (parent ? parent->GetAbsolutePosition() : Vector{0,0});
	}
	Bounds Element::GetAbsoluteBoundaries() {
		auto absPos = GetAbsolutePosition();
		auto vecSize = GetSize();
		return {absPos.x, absPos.y, vecSize.x, vecSize.y};
	}
	Vector Element::GetLocalPosition() {
		return origin.GetCalculated(this) - pivot.GetCalculated(this);
	}
	Vector Element::GetSize() {
		return size.GetCalculated(this);
	}
	// returns boundaries of element within its parent's space
	Bounds Element::GetLocalBoundaries() {
		auto vecPos = GetLocalPosition();
		auto vecSize = GetSize();
		return {vecPos.x, vecPos.y, vecSize.x, vecSize.y};
	}

	// returns the smallest size which would fit the content of the element
	Vector Element::GetMinSize() {
		Vector minSize{0, 0};
	
		if (children.size() > 0) return minSize;

		// get the space required to keep all of the children inside
		for (Element *e : children) {
			// Avoid recusion! Ignore max size calculation of children,
			// which would eventually end up using this function.
			if (e->IsUsingMaxSize()) continue;

			Bounds eb = e->GetLocalBoundaries();
			float maxX = eb.x + eb.width;
			float maxY = eb.y + eb.height;
			if (maxX > minSize.x) minSize.x = maxX;
			if (maxY > minSize.y) minSize.y = maxY;
		}

		return minSize;
	}

	// returns the maximum size this element can extend within its parent
	Vector Element::GetMaxSize() {
		auto vecOrigin = origin.GetCalculated(this) - pivot.GetPixelPart();
		auto parentSize = parent->GetSize();

		Vector backwardsMaximum;
		Vector forwardsMaximum;

		auto pivotPerc = pivot.GetPercentagePart();

		// see how much we can extend before hitting the top left corner
		if (pivotPerc.x <= 0) backwardsMaximum.x = FLT_MAX;
		else backwardsMaximum.x = vecOrigin.x * pivotPerc.x;
		
		if (pivotPerc.y <= 0) backwardsMaximum.y = FLT_MAX;
		else backwardsMaximum.y = vecOrigin.y * pivotPerc.y;

		// see how much we can extend before hitting the bottom right corner
		if (pivotPerc.x >= 1) forwardsMaximum.x = FLT_MAX;
		else forwardsMaximum.x = (parentSize.x - vecOrigin.x) / (1 - pivotPerc.x);

		if (pivotPerc.y >= 1) forwardsMaximum.y = FLT_MAX;
		else forwardsMaximum.y = (parentSize.y - vecOrigin.y) / (1 - pivotPerc.y);

		return {fminf(backwardsMaximum.x, forwardsMaximum.x), fminf(backwardsMaximum.y, forwardsMaximum.y)};
	}

	Element *Element::GetParent() {
		return parent;
	}
	void Element::SetOrigin(std::string x, std::string y) {
		origin.Set(x, y);
	}
	void Element::SetPivot(std::string x, std::string y) {
		pivot.Set(x, y);
	}
	void Element::SetSize(std::string x, std::string y) {
		size.Set(x, y);
	}

	bool Element::IsUsingMaxSize() {
		return size.IsUsingMax();
	}

	bool Element::IsUsingMinSize() {
		return size.IsUsingMin();
	}

	void Element::AddChild(Element *element) {
		if (element->parent != nullptr) {
			element->parent->RemoveChild(element);
		}
		children.insert(element);
		element->parent = this;
	}

	void Element::RemoveChild(Element *element) {
		children.erase(element);
		if (element->parent == this) element->parent = nullptr;
	}

	void Element::Clear() {
		for (Element *e : children) {
			if (e->parent == this) e->parent = nullptr;
		}
		children.empty();
	}

	Color Element::GetColor() {
		return color;
	}
	void Element::SetColor(Color c) {
		color = c;
	}
	void Element::SetColor(std::string cstr) {
		color = Utils::GetColor(cstr.c_str()).value_or(color);
	}

	// sets a simbling which will be used for relative positioning of the element
	void Element::SetRelativeSibling(Element *sibling) {
		if (sibling == nullptr || sibling->parent == parent) relativeSibling = sibling;
	}
	void Element::Draw() {

	}
}
