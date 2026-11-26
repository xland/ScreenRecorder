#include "Cli.h"
#include "MainApp.h"

int WINAPI wWinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ PWSTR cmdline, _In_ int) {
    CliOptions options;
    const int parsed = ParseCommandLine(cmdline, options);
    if (parsed != 0) return parsed;
    if (options.help) return 0;
    if (options.enabled) return RunCli(options);

    MainApp app;
    return app.run();
}
