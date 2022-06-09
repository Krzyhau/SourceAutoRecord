#pragma once

#include "Utils/SDK.hpp"
#include "Element.hpp"

#include <string>

namespace HudPlus {
	class Length {
	public:
		Vector GetPercentagePart() { return percentagePart; };
		Vector GetPixelPart() { return pixelPart; };

		virtual Vector GetCalculated(Element *element);
		void Set(std::string x, std::string y);
		void Set(Vector pixelPart, Vector percentagePart);

		std::string GetRawString() { return rawStringX + " " + rawStringY; }
	protected:
		enum Component {X, Y, BOTH};
		void DecodeStringLength(Component c, std::string lengthStr);
		virtual void DecodeStringLengthPart(Component c, std::string partStr);
	protected:
		Vector percentagePart;
		Vector pixelPart;
	private:
		std::string rawStringX;
		std::string rawStringY;
	};

	// position
	class Position : public Length {
	public:
		virtual Vector GetCalculated(Element *element);
	protected:
		void DecodeStringLengthPart(Component c, std::string partStr) override;
	};

	// size
	enum SizeType {
		VALUE,
		MIN,
		MAX
	};
	class Size : public Length {
	public:
		SizeType GetType(Component c) { return c == X ? typeX : typeY; }
		bool IsUsingMin() { return typeX == MIN || typeY == MIN; }
		bool IsUsingMax() { return typeX == MAX || typeY == MAX; }
		virtual Vector GetCalculated(Element *element);
	protected:
		void DecodeStringLengthPart(Component c, std::string partStr) override;
	protected:
		SizeType typeX;
		SizeType typeY;
	};

	// bounds
	struct Bounds {
		float x;
		float y;
		float width;
		float height;
	};
}