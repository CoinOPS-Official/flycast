/*
	Copyright 2026 flyinghead

	This file is part of Flycast.

	Flycast is free software: you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation, either version 2 of the License, or
	(at your option) any later version.
*/
#pragma once

#include <string>
#include <string_view>

namespace bezel {

enum class ScaleMode {
	Fit,
	Fill,
	Stretch,
};

struct Rect {
	float x = 0.f;
	float y = 0.f;
	float width = 0.f;
	float height = 0.f;
};

struct Layout {
	Rect image;
	Rect viewport;
};

struct Config {
	std::string imagePath;
	int imageWidth = 0;
	int imageHeight = 0;
	Rect viewport;
	ScaleMode scaleMode = ScaleMode::Fit;
	bool viewportSet = false;
	bool valid = false;
};

// Command-line configuration. finishConfiguration() validates the complete set
// after options have been parsed, so options may be supplied in any order.
void reset();
void setImagePath(std::string path);
bool setViewport(std::string_view value, std::string& error);
bool setScaleMode(std::string_view value, std::string& error);
bool finishConfiguration(std::string& error);

const Config& getConfig();
bool isEnabled();

// Pure layout helper used by the renderers and unit tests.
Layout calculateLayout(int outputWidth, int outputHeight, int imageWidth, int imageHeight,
		const Rect& viewport, ScaleMode scaleMode);
Layout getLayout(int outputWidth, int outputHeight);

} // namespace bezel
