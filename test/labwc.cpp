#include <edelib/LabwcSession.h>
#include <edelib/Missing.h>
#include <stdlib.h>
#include <unistd.h>
#include <fstream>
#include <sstream>
#include <string>
#include "UnitTest.h"

EDELIB_NS_USE

static std::string read_all(const std::string &path) {
	std::ifstream in(path);
	std::stringstream ss;
	ss << in.rdbuf();
	return ss.str();
}

UT_FUNC(LabwcEnvironmentTest, "Test labwc environment file helpers")
{
	const char *old = getenv("XDG_CONFIG_HOME");
	std::string saved = old ? old : "";

	char tmpl[] = "/tmp/edelib-labwc-XXXXXX";
	char *dir = mkdtemp(tmpl);
	UT_VERIFY(dir != NULL);
	edelib_setenv("XDG_CONFIG_HOME", dir, 1);

	std::string v;
	UT_VERIFY( labwc_environment_get("XKB_DEFAULT_LAYOUT", v) == false );

	/* creates labwc/ and the file */
	UT_VERIFY( labwc_environment_set("XKB_DEFAULT_LAYOUT", "es") );
	UT_VERIFY( labwc_environment_get("XKB_DEFAULT_LAYOUT", v) );
	UT_VERIFY( v == "es" );

	/* other lines and comments are kept, the variable is replaced in place */
	{
		std::ofstream out(labwc_environment_path(), std::ios::trunc);
		out << "# keyboard\nXKB_DEFAULT_MODEL=pc105\nXKB_DEFAULT_LAYOUT = us,de\nXKB_DEFAULT_LAYOUT=fr\n";
	}
	UT_VERIFY( labwc_environment_get("XKB_DEFAULT_LAYOUT", v) );
	UT_VERIFY( v == "fr" );
	UT_VERIFY( session_keyboard_layout() == "fr" );

	UT_VERIFY( labwc_environment_set("XKB_DEFAULT_LAYOUT", "es,us") );
	UT_VERIFY( read_all(labwc_environment_path()) == "# keyboard\nXKB_DEFAULT_MODEL=pc105\nXKB_DEFAULT_LAYOUT=es,us\n" );
	UT_VERIFY( session_keyboard_layout() == "es" );

	/* a commented assignment is not a value */
	{
		std::ofstream out(labwc_environment_path(), std::ios::trunc);
		out << "#XKB_DEFAULT_LAYOUT=it\n";
	}
	UT_VERIFY( labwc_environment_get("XKB_DEFAULT_LAYOUT", v) == false );

	unlink(labwc_environment_path().c_str());
	std::string sub = std::string(dir) + "/labwc";
	rmdir(sub.c_str());
	rmdir(dir);

	if(saved.empty())
		edelib_unsetenv("XDG_CONFIG_HOME");
	else
		edelib_setenv("XDG_CONFIG_HOME", saved.c_str(), 1);
}
