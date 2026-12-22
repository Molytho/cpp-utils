#ifndef MOLYTHO_CPP_UTILS_SYSTEMD_UTILS_H
#define MOLYTHO_CPP_UTILS_SYSTEMD_UTILS_H

#include <string>
#include <string_view>
#include <vector>

namespace molytho::utils {
    std::string make_unique_identifier();

    namespace systemd {
        std::string escape_string(std::string_view str, bool start_of_string = true);

        struct spawn_context {
            std::string executable;
            std::vector<std::string> arguments;
            std::vector<std::string> environ;
            std::string working_directory;
            std::string unit_name;
            std::string slice;
            bool wait;
        };

        void spawn_as_service(spawn_context context);
        void spawn_as_scope(spawn_context context);
    } // namespace systemd
} // namespace molytho::utils
#endif