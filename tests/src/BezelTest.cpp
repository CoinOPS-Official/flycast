#include "gtest/gtest.h"
#include "rend/bezel.h"

TEST(BezelLayout, FitPreservesWholeImage)
{
	const bezel::Rect viewport { 200.f, 150.f, 1200.f, 900.f };
	const bezel::Layout layout = bezel::calculateLayout(1920, 1080, 1600, 1200,
			viewport, bezel::ScaleMode::Fit);

	EXPECT_FLOAT_EQ(240.f, layout.image.x);
	EXPECT_FLOAT_EQ(0.f, layout.image.y);
	EXPECT_FLOAT_EQ(1440.f, layout.image.width);
	EXPECT_FLOAT_EQ(1080.f, layout.image.height);
	EXPECT_FLOAT_EQ(420.f, layout.viewport.x);
	EXPECT_FLOAT_EQ(135.f, layout.viewport.y);
	EXPECT_FLOAT_EQ(1080.f, layout.viewport.width);
	EXPECT_FLOAT_EQ(810.f, layout.viewport.height);
}

TEST(BezelLayout, FillCropsImageAndKeepsViewportAligned)
{
	const bezel::Rect viewport { 200.f, 150.f, 1200.f, 900.f };
	const bezel::Layout layout = bezel::calculateLayout(1920, 1080, 1600, 1200,
			viewport, bezel::ScaleMode::Fill);

	EXPECT_FLOAT_EQ(0.f, layout.image.x);
	EXPECT_FLOAT_EQ(-180.f, layout.image.y);
	EXPECT_FLOAT_EQ(1920.f, layout.image.width);
	EXPECT_FLOAT_EQ(1440.f, layout.image.height);
	EXPECT_FLOAT_EQ(240.f, layout.viewport.x);
	EXPECT_FLOAT_EQ(0.f, layout.viewport.y);
	EXPECT_FLOAT_EQ(1440.f, layout.viewport.width);
	EXPECT_FLOAT_EQ(1080.f, layout.viewport.height);
}

TEST(BezelLayout, StretchScalesAxesIndependently)
{
	const bezel::Rect viewport { 200.f, 150.f, 1200.f, 900.f };
	const bezel::Layout layout = bezel::calculateLayout(1920, 1080, 1600, 1200,
			viewport, bezel::ScaleMode::Stretch);

	EXPECT_FLOAT_EQ(0.f, layout.image.x);
	EXPECT_FLOAT_EQ(0.f, layout.image.y);
	EXPECT_FLOAT_EQ(1920.f, layout.image.width);
	EXPECT_FLOAT_EQ(1080.f, layout.image.height);
	EXPECT_FLOAT_EQ(240.f, layout.viewport.x);
	EXPECT_FLOAT_EQ(135.f, layout.viewport.y);
	EXPECT_FLOAT_EQ(1440.f, layout.viewport.width);
	EXPECT_FLOAT_EQ(810.f, layout.viewport.height);
}

TEST(BezelConfig, ParsesViewportAndScaleMode)
{
	bezel::reset();
	std::string error;
	ASSERT_TRUE(bezel::setViewport("10,20,640,480", error));
	ASSERT_TRUE(bezel::setScaleMode("FILL", error));

	const bezel::Config& config = bezel::getConfig();
	EXPECT_FLOAT_EQ(10.f, config.viewport.x);
	EXPECT_FLOAT_EQ(20.f, config.viewport.y);
	EXPECT_FLOAT_EQ(640.f, config.viewport.width);
	EXPECT_FLOAT_EQ(480.f, config.viewport.height);
	EXPECT_EQ(bezel::ScaleMode::Fill, config.scaleMode);
}
