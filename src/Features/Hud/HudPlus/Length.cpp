#include "Length.hpp"


namespace HudPlus {

	void Length::Set(Vector pixelPart, Vector percentagePart) {
		this->percentagePart = percentagePart;
		this->pixelPart = pixelPart;

		// generate custom raw string
		rawStringX = "";
		rawStringY = "";
		if (pixelPart.x != 0 || percentagePart.x == 0) {
			rawStringX = std::to_string(pixelPart.x) + "px";
		}
		if (percentagePart.x != 0) {
			if(pixelPart.x != 0 && percentagePart.x>0) rawStringX += "+";
			rawStringX += std::to_string(percentagePart.x * 100) + "%";
		}
		if (pixelPart.y != 0 || percentagePart.y == 0) {
			rawStringY = std::to_string(pixelPart.y) + "px";
		}
		if (percentagePart.y != 0) {
			if(pixelPart.y != 0 && percentagePart.y>0) rawStringY += "+";
			rawStringY += std::to_string(percentagePart.y * 100) + "%";
		}
	}

	Vector Length::GetCalculated(Element *element) {
		// pixel value can be given directly to output
		Vector calcLen = pixelPart;
		// we need parent to determine percentage value.
		// every element should have parent, so let's just ignore percentage value if we don't have one
		auto parent = element->GetParent();
		if (parent != nullptr) {
			Bounds parentBounds = parent->GetLocalBoundaries();
			calcLen.x += parentBounds.width * percentagePart.x;
			calcLen.y += parentBounds.height * percentagePart.y;
		}
		return calcLen;
	}

	// tries to convert arithmetic value of percentage and pixel part of length from string
	void Length::Set(std::string x, std::string y) {
		if (x.length() > 0) {
			rawStringX = x;
			DecodeStringLength(Component::X, x);
		}
		if (y.length() > 0) {
			rawStringX = y;
			DecodeStringLength(Component::Y, y);
		}
	}

	void Length::DecodeStringLength(Component c, std::string lengthStr) {
		// reset values
		if (c != Y) {
			pixelPart.x = 0;
			percentagePart.x = 0;
		}
		if (c != X) {
			pixelPart.x = 0;
			percentagePart.x = 0;
		}

		// decode string
		int segmentStart = 0;
		for (int i = 0; i <= lengthStr.size(); i++) {
			if (i < lengthStr.size() && lengthStr[i] != '+' && lengthStr[i] != '-') continue;
			// new segment. try to parse it
			if (segmentStart == i) continue;

			DecodeStringLengthPart(c, lengthStr.substr(segmentStart, i - segmentStart));

			segmentStart = i;
		}
	}

	void Length::DecodeStringLengthPart(Component c, std::string partStr) {
		// doing normal string to number conversion
		bool isPercent = false;
		float value = 0.0f;
		if (partStr.size() > 0) {
			sscanf(partStr.c_str(), "%f", &value);
			isPercent = partStr[partStr.size() - 1] == '%';
		}

		// assigning the value to correct part and components
		if (c != Y) {
			if (isPercent) {
				percentagePart.x += value * 0.01f;
			} else {
				pixelPart.x += value;
			}
		}
		if (c != X) {
			if (isPercent) {
				percentagePart.y += value * 0.01f;
			} else {
				pixelPart.y += value;
			}
		}
	}

	Vector Position::GetCalculated(Element *element) {
		return Length::GetCalculated(element);
	}

	void Position::DecodeStringLengthPart(Component c, std::string partStr) {
		// checking if string is a position alias
		const std::string aliases[] = {"top", "left", "begin", "middle", "center", "bottom", "right", "end"};
		const Component aliasComp[] = {Y, X, BOTH, BOTH, BOTH, Y, X, BOTH};
		const float aliasValues[] = {0, 0, 0, 0.5, 0.5, 1, 1, 1};

		for (int i = 0; i < 8; i++) {
			if (aliasComp[i] != BOTH && aliasComp[i] != c) continue;
			if (partStr == aliases[i]) {
				float value = aliasValues[i];
				if (c != Y) {
					percentagePart.x += value;
				}
				if (c != X) {
					percentagePart.y += value;
				}
			}
		}

		// if not, just do regular parsing
		Length::DecodeStringLengthPart(c, partStr);
	}

	void Size::DecodeStringLengthPart(Component c, std::string partStr) {
		SizeType type = VALUE;
		// checking if string is a size alias
		if (partStr == "auto" || partStr == "min") {
			type = MIN;
		} else if (partStr == "max") {
			type = MAX;
		}

		if (c != Y) {
			typeX = type;
		}
		if (c != X) {
			typeY = type;
		}

		// do regular decoding if size alias was not used
		if (type == VALUE) {
			Length::DecodeStringLengthPart(c, partStr);
		}
	}

	Vector Size::GetCalculated(Element *element) {
		Vector size = Length::GetCalculated(element);
		if (typeX == MIN || typeY == MIN) {
			Vector minSize = element->GetMinSize();
			if (typeX == MIN) {
				size.x = minSize.x;
			}
			if (typeY == MIN) {
				size.y = minSize.y;
			}
		}
		if (typeX == MAX || typeY == MAX) {
			Vector minSize = element->GetMaxSize();
			if (typeX == MAX) {
				size.x = minSize.x;
			}
			if (typeY == MAX) {
				size.y = minSize.y;
			}
		}
		return size;
	}

}  // namespace HudPlus