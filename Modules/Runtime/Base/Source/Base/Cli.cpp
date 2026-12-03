
#include "./Cli.h"
#include <algorithm>

namespace eokas::cli {
    
    String Option::toString() const {
        return String::format("\t%s\t\t\t\t%s (default:%s)\n", name.cstr(), info.cstr(), value.string().cstr());
    }
    
    Command::Command()
        : name(), info(), options(), func(), subCommands() {
    }
    
    Command::Command(const String& name, const String& info)
        : name(name), info(info), options(), func(), subCommands() {
    }
    
    Command& Command::option(const String& name, const String& info, const StringValue& defaultValue) {
        Option& opt = this->options[name];
        opt.name = name;
        opt.info = info;
        opt.value = defaultValue;
        
        return *this;
    }
    
    Command& Command::action(const Func& func) {
        this->func = func;
        return *this;
    }
    
    Command& Command::subCommand(const String& name, const String& info) {
        Command& cmd = this->subCommands[name];
        cmd.name = name;
        cmd.info = info;
        
        return cmd;
    }
    
    StringValue Command::fetchValue(const String& shortName) const {
        auto opt = this->fetchOption(shortName);
        if (opt == std::nullopt)
            return StringValue();
        return opt->value;
    }
    
    std::optional<Option> Command::fetchOption(const String& shortName) const {
        for (auto& iter: this->options) {
            auto fragments = iter.first.split(",");
            if (std::find(fragments.begin(), fragments.end(), shortName) != fragments.end())
                return iter.second;
        }
        return std::nullopt;
    }
    
    std::optional<Command> Command::fetchCommand(const String& shortName) const {
        for (auto& iter: this->subCommands) {
            auto fragments = iter.first.split(",");
            if (std::find(fragments.begin(), fragments.end(), shortName) != fragments.end())
                return iter.second;
        }
        return std::nullopt;
    }
    
    String Command::toString() const {
        String str = String::format("%s\t\t\t\t%s\n", name.cstr(), info.cstr());
        for (auto& opt: this->options) {
            str += opt.second.toString();
        }
        for (auto& cmd: this->subCommands) {
            str += cmd.second.toString();
        }
        return str;
    }
    
    void Command::exec(size_t argc, char const* const* argv) {
        if (argc <= 0 || this->name != String(argv[0]))
            throw std::invalid_argument("Invalid arguments");

        this->extras.clear();

        if (argc > 1 && this->subCommands.size() > 0) {
            String cmdName = argv[1];
            for (auto& cmd: this->subCommands) {
                auto fragments = cmd.first.split(",");
                if (std::find(fragments.begin(), fragments.end(), cmdName) == fragments.end())
                    continue;
                return cmd.second.exec(argc - 1, argv + 1);
            }

            if (this->options.size() <= 0)
                throw std::invalid_argument("Invalid arguments.");
        }

        bool passthrough = false;
        for (size_t i = 1; i < argc; i++) {
            String arg = argv[i];
            if (passthrough) {
                this->extras.push_back(arg);
                continue;
            }
            if (arg == "--") {
                passthrough = true;
                continue;
            }

            bool matchedOption = false;
            for (auto& opt: this->options) {
                auto fragments = opt.first.split(",");
                if (std::find(fragments.begin(), fragments.end(), arg) == fragments.end())
                    continue;

                matchedOption = true;
                if (i + 1 < argc) {
                    String next = argv[i + 1];
                    if (next != "--" && !next.startsWith("-")) {
                        opt.second.value = next;
                        i += 1;
                    }
                    else {
                        opt.second.value = "true";
                    }
                }
                else {
                    opt.second.value = "true";
                }
                break;
            }

            if (matchedOption)
                continue;

            if (arg.startsWith("-") && arg != "-")
                throw std::invalid_argument(String::format("Unknown option '%s'.", arg.cstr()).cstr());

            this->extras.push_back(arg);
        }

        return this->func(*this);
    }
    
    void Command::exec(const std::vector<const char*>& args) {
        this->exec(args.size(), args.data());
    }
    
}
