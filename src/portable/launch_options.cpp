#include "launch_options.h"

#include <cstddef>

namespace s3re::portable {

namespace {

struct LaunchOption {
    const char* name;
    const char* variable;
};
constexpr LaunchOption kOptions[] = {
    {"--network-relay", "S3RE_NETWORK_RELAY"},
    {"--network-relay-key", "S3RE_NETWORK_RELAY_KEY"},
    {"--lobby-server", "S3RE_LOBBY_SERVER"},
};

const LaunchOption* OptionOf(const std::string& name) {
    for (const LaunchOption& option : kOptions) {
        if (name == option.name) {
            return &option;
        }
    }
    return nullptr;
}

}  // namespace

std::string TakeLaunchOptions(std::vector<std::string>* arguments,
                              std::vector<std::pair<std::string, std::string>>* variables) {
    std::vector<std::string> left;
    for (std::size_t k = 0; k < arguments->size(); ++k) {
        const std::string& argument = (*arguments)[k];
        const std::size_t equals = argument.find('=');
        const LaunchOption* const option = k == 0 ? nullptr : OptionOf(argument.substr(0, equals));  // (0: the program)
        if (option == nullptr) {
            left.push_back(argument);
            continue;
        }
        std::string value;
        if (equals != std::string::npos) {
            value = argument.substr(equals + 1);
        } else if (k + 1 < arguments->size()) {
            value = (*arguments)[++k];
        }
        if (value.empty() || value.starts_with("--")) {
            return std::string(option->name) + " needs a value";
        }
        variables->emplace_back(option->variable, value);
    }
    *arguments = left;
    return {};
}

}  // namespace s3re::portable
