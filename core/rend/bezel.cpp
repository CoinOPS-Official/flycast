/*
	Copyright 2026 flyinghead

	This file is part of Flycast.

	Flycast is free software: you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation, either version 2 of the License, or
	(at your option) any later version.
*/
#include "bezel.h"

#include "types.h"
#ifndef LIBRETRO
#include "cfg/option.h"
#include "stdclass.h"
#endif

#include <stb_image.h>

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <utility>
#include <vector>

namespace bezel {

static Config bezelConfig;

void reset()
{
	bezelConfig = {};
}

void setImagePath(std::string path)
{
	bezelConfig.imagePath = std::move(path);
	bezelConfig.valid = false;
}

static bool parsePositiveFloat(std::string_view value, float& result)
{
	if (value.empty())
		return false;
	std::string text(value);
	char *end = nullptr;
	errno = 0;
	result = std::strtof(text.c_str(), &end);
	return errno != ERANGE && end == text.c_str() + text.size() && std::isfinite(result) && result > 0.f;
}

static bool parseFloat(std::string_view value, float& result)
{
	if (value.empty())
		return false;
	std::string text(value);
	char *end = nullptr;
	errno = 0;
	result = std::strtof(text.c_str(), &end);
	return errno != ERANGE && end == text.c_str() + text.size() && std::isfinite(result);
}

static std::vector<std::string_view> split(std::string_view value, char delimiter)
{
	std::vector<std::string_view> fields;
	size_t start = 0;
	while (start <= value.size())
	{
		size_t end = value.find(delimiter, start);
		fields.push_back(value.substr(start, end == std::string_view::npos ? value.size() - start : end - start));
		if (end == std::string_view::npos)
			break;
		start = end + 1;
	}
	return fields;
}

bool setViewport(std::string_view value, std::string& error)
{
	Rect viewport;
	auto fields = split(value, ':');
	if (fields.size() == 4)
	{
		if (!parseFloat(fields[0], viewport.x) || !parseFloat(fields[1], viewport.y)
				|| !parsePositiveFloat(fields[2], viewport.width) || !parsePositiveFloat(fields[3], viewport.height))
		{
			error = "viewport must contain numeric x:y:width:height values with positive width and height";
			return false;
		}
	}
	else
	{
		fields = split(value, 'x');
		if (fields.size() != 2 || !parsePositiveFloat(fields[0], viewport.width)
				|| !parsePositiveFloat(fields[1], viewport.height))
		{
			error = "viewport must be x:y:width:height or widthxheight";
			return false;
		}
		// A size-only viewport is centered once the image dimensions are known.
		viewport.x = viewport.y = -1.f;
	}
	bezelConfig.viewport = viewport;
	bezelConfig.viewportSet = true;
	bezelConfig.valid = false;
	return true;
}

bool setScaleMode(std::string_view value, std::string& error)
{
	std::string mode(value);
	std::transform(mode.begin(), mode.end(), mode.begin(), [](unsigned char c) { return (char)std::tolower(c); });
	if (mode == "fit")
		bezelConfig.scaleMode = ScaleMode::Fit;
	else if (mode == "fill")
		bezelConfig.scaleMode = ScaleMode::Fill;
	else if (mode == "stretch")
		bezelConfig.scaleMode = ScaleMode::Stretch;
	else
	{
		error = "scale mode must be fit, fill, or stretch";
		return false;
	}
	bezelConfig.valid = false;
	return true;
}

bool finishConfiguration(std::string& error)
{
	bezelConfig.valid = false;
	if (bezelConfig.imagePath.empty())
		return true;
	if (!bezelConfig.viewportSet)
	{
		error = "rend.BezelFile requires rend.BezelViewport";
		return false;
	}

	FILE *file = nowide::fopen(bezelConfig.imagePath.c_str(), "rb");
	if (file == nullptr)
	{
		error = "cannot open bezel image '" + bezelConfig.imagePath + "'";
		return false;
	}
	int channels = 0;
	const bool imageValid = stbi_info_from_file(file, &bezelConfig.imageWidth, &bezelConfig.imageHeight, &channels) != 0;
	std::fclose(file);
	if (!imageValid || bezelConfig.imageWidth <= 0 || bezelConfig.imageHeight <= 0)
	{
		error = "cannot read bezel image '" + bezelConfig.imagePath + "'";
		return false;
	}

	if (bezelConfig.viewport.x == -1.f && bezelConfig.viewport.y == -1.f)
	{
		bezelConfig.viewport.x = (bezelConfig.imageWidth - bezelConfig.viewport.width) / 2.f;
		bezelConfig.viewport.y = (bezelConfig.imageHeight - bezelConfig.viewport.height) / 2.f;
	}
	if (bezelConfig.viewport.x < 0.f || bezelConfig.viewport.y < 0.f
			|| bezelConfig.viewport.x + bezelConfig.viewport.width > bezelConfig.imageWidth
			|| bezelConfig.viewport.y + bezelConfig.viewport.height > bezelConfig.imageHeight)
	{
		error = "bezel viewport must be inside the image bounds";
		return false;
	}

	bezelConfig.valid = true;
	return true;
}

void loadFromConfig()
{
#ifndef LIBRETRO
	reset();
	setImagePath(config::BezelFile.get());
	if (bezelConfig.imagePath.empty())
		return;

	std::string error;
	if (!setViewport(config::BezelViewport.get(), error)
			|| !setScaleMode(config::BezelScale.get(), error)
			|| !finishConfiguration(error))
		WARN_LOG(COMMON, "Bezel disabled: %s", error.c_str());
#endif
}

const Config& getConfig()
{
	return bezelConfig;
}

bool isEnabled()
{
	return bezelConfig.valid;
}

Layout calculateLayout(int outputWidth, int outputHeight, int imageWidth, int imageHeight,
		const Rect& viewport, ScaleMode scaleMode)
{
	Layout layout;
	if (outputWidth <= 0 || outputHeight <= 0 || imageWidth <= 0 || imageHeight <= 0)
		return layout;

	double scaleX = (double)outputWidth / imageWidth;
	double scaleY = (double)outputHeight / imageHeight;
	if (scaleMode != ScaleMode::Stretch)
	{
		const double scale = scaleMode == ScaleMode::Fit ? std::min(scaleX, scaleY) : std::max(scaleX, scaleY);
		scaleX = scaleY = scale;
	}

	layout.image.width = (float)(imageWidth * scaleX);
	layout.image.height = (float)(imageHeight * scaleY);
	layout.image.x = (outputWidth - layout.image.width) / 2.f;
	layout.image.y = (outputHeight - layout.image.height) / 2.f;
	layout.viewport.x = layout.image.x + (float)(viewport.x * scaleX);
	layout.viewport.y = layout.image.y + (float)(viewport.y * scaleY);
	layout.viewport.width = (float)(viewport.width * scaleX);
	layout.viewport.height = (float)(viewport.height * scaleY);
	return layout;
}

Layout getLayout(int outputWidth, int outputHeight)
{
	if (!isEnabled())
		return {};
	return calculateLayout(outputWidth, outputHeight, bezelConfig.imageWidth, bezelConfig.imageHeight,
			bezelConfig.viewport, bezelConfig.scaleMode);
}

} // namespace bezel
