
#pragma once
#include "./Header.h"
#include "./String.h"
#include <optional>

namespace eokas::cli {
    
    struct Option {
        String name = "";
        String info = "";
        StringValue value = StringValue::falseValue;
        
        String toString() const;
    };
    
    struct Command {
        using Func = std::function<void(const Command& cmd)>;
        
        String name;
        String info;
        std::map<String, Option> options = {};
        Func func;
        
        std::map<String, Command> subCommands = {};
        std::vector<String> extras = {};
        
        Command();
        
        Command(const String& name, const String& info = "");
        
        Command& option(const String& name, const String& info, const StringValue& defaultValue);
        
        Command& action(const Func& func);
        
        Command& subCommand(const String& name, const String& info);
        
        StringValue fetchValue(const String& shortName) const;
        
        std::optional<Option> fetchOption(const String& shortName) const;
        
        std::optional<Command> fetchCommand(const String& shortName) const;

        const std::vector<String>& remaining() const { return extras; }
        
        String toString() const;
        
        void exec(size_t argc, char const* const* argv);
        
        void exec(const std::vector<const char*>& args);
    };
    
}
