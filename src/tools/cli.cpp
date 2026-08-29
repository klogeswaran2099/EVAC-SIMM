#include <cstdio>
#include <cstring>
#include <string>
#include "core/params.hpp"
#include "core/errors.hpp"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::fprintf(stderr, "EVAC-SIM v1.1.0\n");
        std::fprintf(stderr, "Usage: evacsim <command> [options]\n");
        std::fprintf(stderr, "Commands:\n");
        std::fprintf(stderr, "  validate    Validate parameter files\n");
        return 1;
    }

    std::string command = argv[1];

    if (command == "validate") {
        std::string params_dir = "params/";
        for (int i = 2; i < argc - 1; ++i) {
            if (std::strcmp(argv[i], "--params") == 0) {
                params_dir = argv[i + 1];
            }
        }
        try {
            auto params = evacsim::load_parameters(params_dir);
            std::printf("All parameter validations passed.\n");
            std::printf("  SFPE a = %.3f, jam density = %.2f p/m2\n",
                        params.sfpe.a_m2_per_person,
                        params.sfpe.density_jam_pm2);
            std::printf("  Weidmann v0 = %.2f m/s, D_max = %.1f p/m2\n",
                        params.weidmann.v0_ref_ms,
                        params.weidmann.density_jam_pm2);
            return 0;
        } catch (const evacsim::EvacsimError& e) {
            std::fprintf(stderr, "%s\n", e.format().c_str());
            return 1;
        }
    }

    std::printf("Command '%s' not yet implemented.\n", command.c_str());
    return 0;
}