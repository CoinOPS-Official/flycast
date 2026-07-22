#include "gtest/gtest.h"
#include "stdclass.h"

namespace {

class UserPathGuard
{
public:
	UserPathGuard()
		: configRoot(get_writable_config_path("")), dataRoot(get_writable_data_path(""))
	{
	}

	~UserPathGuard()
	{
		set_user_config_dir(configRoot.empty() ? "." : configRoot);
		set_user_data_dir(dataRoot.empty() ? "." : dataRoot);
	}

private:
	std::string configRoot;
	std::string dataRoot;
};

} // namespace

TEST(PathTest, UserRootsControlAllCentralizedPaths)
{
	UserPathGuard guard;
#ifdef _WIN32
	const std::string root = R"(C:\tmp\coinops\emulators\flycast)";
	const std::string separator = "\\";
#else
	const std::string root = "/tmp/coinops/emulators/flycast";
	const std::string separator = "/";
#endif

	set_user_config_dir(root);
	set_user_data_dir(root);

	const std::string dataFile = "coinops-portable-path-test.dat";
	EXPECT_EQ(root + separator + "emu.cfg", get_writable_config_path("emu.cfg"));
	EXPECT_EQ(root + separator + "emu.cfg", get_readonly_config_path("emu.cfg"));
	EXPECT_EQ(root + separator + dataFile, get_writable_data_path(dataFile));
	EXPECT_EQ(root + separator + dataFile, get_readonly_data_path(dataFile));
}
