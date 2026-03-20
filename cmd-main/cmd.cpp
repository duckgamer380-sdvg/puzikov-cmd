#include <iostream>
#include <vector>
#include <string>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <memory>
#include <unordered_map>
#include <iomanip>

namespace fs = std::filesystem;

class TerminalColor {
private:
    static constexpr const char* RESET = "\033[0m";
    static constexpr const char* BOLD = "\033[1m";

public:
    enum class Color {
        BLACK, RED, GREEN, YELLOW, BLUE, PURPLE, CYAN, WHITE
    };

    enum class Background {
        BLACK, RED, GREEN, BLUE
    };

    static std::string SetColor(Color color) {
        switch (color) {
        case Color::BLACK:  return "\033[30m";
        case Color::RED:    return "\033[31m";
        case Color::GREEN:  return "\033[32m";
        case Color::YELLOW: return "\033[33m";
        case Color::BLUE:   return "\033[34m";
        case Color::PURPLE: return "\033[35m";
        case Color::CYAN:   return "\033[36m";
        case Color::WHITE:  return "\033[37m";
        default: return RESET;
        }
    }

    static std::string SetBackground(Background bg) {
        switch (bg) {
        case Background::BLACK: return "\033[40m";
        case Background::RED:   return "\033[41m";
        case Background::GREEN: return "\033[42m";
        case Background::BLUE:  return "\033[44m";
        default: return RESET;
        }
    }

    static std::string Bold() { return BOLD; }
    static std::string Reset() { return RESET; }

    static std::string Error() { return Bold() + SetColor(Color::RED); }
    static std::string Success() { return Bold() + SetColor(Color::GREEN); }
    static std::string Info() { return SetColor(Color::CYAN); }
    static std::string Warning() { return Bold() + SetColor(Color::YELLOW); }
    static std::string Prompt() { return SetColor(Color::GREEN); }
};

class ICommand {
protected:
    fs::path& currentPath_;
    std::vector<std::string> args_;

public:
    explicit ICommand(fs::path& path) : currentPath_(path) {}
    virtual ~ICommand() = default;

    void SetArgs(const std::vector<std::string>& args) {
        args_ = args;
    }

    virtual std::string GetName() const = 0;
    virtual std::string GetDescription() const = 0;
    virtual bool Execute() = 0;

protected:
    bool ValidateArgCount(size_t expected, size_t max = 0) const {
        size_t argCount = args_.size();
        if (max == 0) max = expected;

        if (argCount < expected) {
            std::cout << TerminalColor::Error()
                << "Error: insufficient arguments. Expected " << expected
                << TerminalColor::Reset() << std::endl;
            return false;
        }

        if (argCount > max) {
            std::cout << TerminalColor::Error()
                << "Error: too many arguments. Maximum " << max
                << TerminalColor::Reset() << std::endl;
            return false;
        }

        return true;
    }

    std::string GetArg(size_t index) const {
        if (index < args_.size()) {
            return args_[index];
        }
        return "";
    }
};

class HelpCommand : public ICommand {
public:
    using ICommand::ICommand;

    std::string GetName() const override { return "help"; }
    std::string GetDescription() const override { return "Show this help message"; }

    bool Execute() override {
        std::cout << TerminalColor::Bold() << TerminalColor::SetColor(TerminalColor::Color::WHITE)
            << "\n═══════════════════════════════════════════\n"
            << "        AVAILABLE COMMANDS\n"
            << "═══════════════════════════════════════════\n\n"
            << TerminalColor::Reset();

        std::cout << TerminalColor::SetColor(TerminalColor::Color::GREEN) << "help"
            << TerminalColor::Reset() << "     - " << GetDescription() << "\n"
            << TerminalColor::SetColor(TerminalColor::Color::GREEN) << "pwd"
            << TerminalColor::Reset() << "      - Show current working directory\n"
            << TerminalColor::SetColor(TerminalColor::Color::GREEN) << "cd <dir>"
            << TerminalColor::Reset() << "   - Change to specified directory\n"
            << TerminalColor::SetColor(TerminalColor::Color::GREEN) << "ls"
            << TerminalColor::Reset() << "       - List directory contents\n"
            << TerminalColor::SetColor(TerminalColor::Color::GREEN) << "mkdir <name>"
            << TerminalColor::Reset() << " - Create a new directory\n"
            << TerminalColor::SetColor(TerminalColor::Color::GREEN) << "touch <file>"
            << TerminalColor::Reset() << "  - Create an empty file\n"
            << TerminalColor::SetColor(TerminalColor::Color::GREEN) << "rm <name>"
            << TerminalColor::Reset() << "     - Remove file or directory\n"
            << TerminalColor::SetColor(TerminalColor::Color::GREEN) << "cat <file>"
            << TerminalColor::Reset() << "     - Display file contents\n"
            << TerminalColor::SetColor(TerminalColor::Color::GREEN) << "exit"
            << TerminalColor::Reset() << "     - Exit the program\n"
            << std::endl;
        return true;
    }
};

class PwdCommand : public ICommand {
public:
    using ICommand::ICommand;

    std::string GetName() const override { return "pwd"; }
    std::string GetDescription() const override { return "Show current working directory"; }

    bool Execute() override {
        std::cout << TerminalColor::Info()
            << currentPath_.string()
            << TerminalColor::Reset() << std::endl;
        return true;
    }
};

class CdCommand : public ICommand {
public:
    using ICommand::ICommand;

    std::string GetName() const override { return "cd"; }
    std::string GetDescription() const override { return "Change to specified directory"; }

    bool Execute() override {
        if (!ValidateArgCount(1, 1)) return false;

        std::string target = GetArg(0);

        try {
            if (target == "..") {
                if (currentPath_.has_parent_path()) {
                    currentPath_ = currentPath_.parent_path();
                }
            }
            else if (target == "/" || target == "\\") {
                currentPath_ = currentPath_.root_path();
            }
            else {
                fs::path newPath = currentPath_ / target;
                newPath = fs::weakly_canonical(newPath);

                if (fs::exists(newPath) && fs::is_directory(newPath)) {
                    currentPath_ = newPath;
                }
                else {
                    std::cout << TerminalColor::Error()
                        << "Directory not found: " << target
                        << TerminalColor::Reset() << std::endl;
                    return false;
                }
            }
            return true;
        }
        catch (const fs::filesystem_error& e) {
            std::cout << TerminalColor::Error()
                << "Error changing directory: " << e.what()
                << TerminalColor::Reset() << std::endl;
            return false;
        }
    }
};

class ListCommand : public ICommand {
public:
    using ICommand::ICommand;

    std::string GetName() const override { return "ls"; }
    std::string GetDescription() const override { return "List directory contents"; }

    bool Execute() override {
        try {
            std::cout << TerminalColor::Bold() << TerminalColor::SetColor(TerminalColor::Color::WHITE)
                << "\nContents of: " << currentPath_.string() << "\n"
                << "─────────────────────────────────────\n"
                << TerminalColor::Reset();

            bool hasItems = false;

            for (const auto& entry : fs::directory_iterator(currentPath_)) {
                hasItems = true;
                if (entry.is_directory()) {
                    std::cout << TerminalColor::SetColor(TerminalColor::Color::GREEN)
                        << "[DIR]  " << entry.path().filename().string();
                }
                else if (entry.is_regular_file()) {
                    auto size = fs::file_size(entry);
                    std::cout << TerminalColor::SetColor(TerminalColor::Color::CYAN)
                        << "[FILE] " << entry.path().filename().string()
                        << TerminalColor::Reset()
                        << " (" << size << " bytes)";
                }
                else {
                    std::cout << TerminalColor::SetColor(TerminalColor::Color::YELLOW)
                        << "[LINK] " << entry.path().filename().string();
                }
                std::cout << TerminalColor::Reset() << std::endl;
            }

            if (!hasItems) {
                std::cout << TerminalColor::Warning()
                    << "Directory is empty"
                    << TerminalColor::Reset() << std::endl;
            }

            return true;
        }
        catch (const fs::filesystem_error& e) {
            std::cout << TerminalColor::Error()
                << "Error reading directory: " << e.what()
                << TerminalColor::Reset() << std::endl;
            return false;
        }
    }
};

class MakeDirectoryCommand : public ICommand {
public:
    using ICommand::ICommand;

    std::string GetName() const override { return "mkdir"; }
    std::string GetDescription() const override { return "Create a new directory"; }

    bool Execute() override {
        if (!ValidateArgCount(1, 1)) return false;

        std::string dirName = GetArg(0);
        fs::path newDir = currentPath_ / dirName;

        try {
            if (fs::create_directory(newDir)) {
                std::cout << TerminalColor::Success()
                    << "✓ Directory created: " << dirName
                    << TerminalColor::Reset() << std::endl;
                return true;
            }
            else {
                std::cout << TerminalColor::Error()
                    << "Failed to create directory (may already exist)"
                    << TerminalColor::Reset() << std::endl;
                return false;
            }
        }
        catch (const fs::filesystem_error& e) {
            std::cout << TerminalColor::Error()
                << "Error creating directory: " << e.what()
                << TerminalColor::Reset() << std::endl;
            return false;
        }
    }
};

class TouchCommand : public ICommand {
public:
    using ICommand::ICommand;

    std::string GetName() const override { return "touch"; }
    std::string GetDescription() const override { return "Create an empty file"; }

    bool Execute() override {
        if (!ValidateArgCount(1, 1)) return false;

        std::string fileName = GetArg(0);
        fs::path newFile = currentPath_ / fileName;

        try {
            std::ofstream file(newFile);
            if (file) {
                std::cout << TerminalColor::Success()
                    << "✓ File created: " << fileName
                    << TerminalColor::Reset() << std::endl;
                return true;
            }
            else {
                std::cout << TerminalColor::Error()
                    << "Failed to create file"
                    << TerminalColor::Reset() << std::endl;
                return false;
            }
        }
        catch (const std::exception& e) {
            std::cout << TerminalColor::Error()
                << "Error: " << e.what()
                << TerminalColor::Reset() << std::endl;
            return false;
        }
    }
};

class RemoveCommand : public ICommand {
public:
    using ICommand::ICommand;

    std::string GetName() const override { return "rm"; }
    std::string GetDescription() const override { return "Remove file or directory"; }

    bool Execute() override {
        if (!ValidateArgCount(1, 1)) return false;

        std::string target = GetArg(0);
        fs::path path = currentPath_ / target;

        try {
            if (!fs::exists(path)) {
                std::cout << TerminalColor::Error()
                    << "Item not found: " << target
                    << TerminalColor::Reset() << std::endl;
                return false;
            }

            uintmax_t removedCount = fs::remove_all(path);
            std::cout << TerminalColor::Success()
                << "✓ Removed items: " << removedCount
                << TerminalColor::Reset() << std::endl;
            return true;
        }
        catch (const fs::filesystem_error& e) {
            std::cout << TerminalColor::Error()
                << "Error removing: " << e.what()
                << TerminalColor::Reset() << std::endl;
            return false;
        }
    }
};

class CatCommand : public ICommand {
public:
    using ICommand::ICommand;

    std::string GetName() const override { return "cat"; }
    std::string GetDescription() const override { return "Display file contents"; }

    bool Execute() override {
        if (!ValidateArgCount(1, 1)) return false;

        std::string fileName = GetArg(0);
        fs::path filePath = currentPath_ / fileName;

        try {
            if (!fs::exists(filePath) || !fs::is_regular_file(filePath)) {
                std::cout << TerminalColor::Error()
                    << "File not found: " << fileName
                    << TerminalColor::Reset() << std::endl;
                return false;
            }

            std::ifstream file(filePath);
            if (!file.is_open()) {
                std::cout << TerminalColor::Error()
                    << "Failed to open file"
                    << TerminalColor::Reset() << std::endl;
                return false;
            }

            std::cout << TerminalColor::Bold() << TerminalColor::SetColor(TerminalColor::Color::WHITE)
                << "\n─── " << fileName << " ───\n"
                << TerminalColor::Reset();

            std::string line;
            int lineNum = 1;
            while (std::getline(file, line)) {
                std::cout << TerminalColor::SetColor(TerminalColor::Color::CYAN)
                    << std::setw(4) << lineNum++ << " │ "
                    << TerminalColor::Reset() << line << std::endl;
            }

            file.close();
            return true;
        }
        catch (const std::exception& e) {
            std::cout << TerminalColor::Error()
                << "Error: " << e.what()
                << TerminalColor::Reset() << std::endl;
            return false;
        }
    }
};

class ExitCommand : public ICommand {
public:
    using ICommand::ICommand;

    std::string GetName() const override { return "exit"; }
    std::string GetDescription() const override { return "Exit the program"; }

    bool Execute() override {
        std::cout << TerminalColor::Warning()
            << "Shutting down..."
            << TerminalColor::Reset() << std::endl;
        return false;
    }
};

class CommandRegistry {
private:
    std::unordered_map<std::string, std::unique_ptr<ICommand>> commands_;
    fs::path& currentPath_;

public:
    explicit CommandRegistry(fs::path& path) : currentPath_(path) {
        RegisterCommand<HelpCommand>();
        RegisterCommand<PwdCommand>();
        RegisterCommand<CdCommand>();
        RegisterCommand<ListCommand>();
        RegisterCommand<MakeDirectoryCommand>();
        RegisterCommand<TouchCommand>();
        RegisterCommand<RemoveCommand>();
        RegisterCommand<CatCommand>();
        RegisterCommand<ExitCommand>();
    }

    template<typename T>
    void RegisterCommand() {
        auto cmd = std::make_unique<T>(currentPath_);
        commands_[cmd->GetName()] = std::move(cmd);
    }

    ICommand* GetCommand(const std::string& name) {
        auto it = commands_.find(name);
        if (it != commands_.end()) {
            return it->second.get();
        }
        return nullptr;
    }

    void ShowAvailableCommands() {
        auto helpCmd = GetCommand("help");
        if (helpCmd) helpCmd->Execute();
    }
};

class CommandParser {
private:
    std::vector<std::string> ParseArguments(const std::string& input) {
        std::vector<std::string> args;
        std::stringstream ss(input);
        std::string arg;

        while (ss >> arg) {
            args.push_back(arg);
        }

        return args;
    }

public:
    std::pair<std::string, std::vector<std::string>> Parse(const std::string& input) {
        auto args = ParseArguments(input);

        if (args.empty()) {
            return { "", {} };
        }

        std::string command = args[0];
        args.erase(args.begin());

        return { command, args };
    }
};

class FileManager {
private:
    fs::path currentPath_;
    CommandRegistry registry_;
    CommandParser parser_;
    bool isRunning_;

    void ShowWelcomeMessage() {
        std::cout << TerminalColor::Bold() << TerminalColor::SetColor(TerminalColor::Color::WHITE)
            << "\n╔═══════════════════════════════════════╗\n"
            << "║        FILE MANAGER v2.0             ║\n"
            << "║         Modern Approach              ║\n"
            << "╚═══════════════════════════════════════╝\n"
            << TerminalColor::Reset();

        std::cout << TerminalColor::Info()
            << "Current directory: " << currentPath_.string() << "\n"
            << "Type 'help' for command list\n"
            << TerminalColor::Reset() << std::endl;
    }

    void ShowPrompt() {
        std::cout << TerminalColor::Prompt()
            << "▓ " << currentPath_.filename().string()
            << TerminalColor::SetColor(TerminalColor::Color::WHITE)
            << " › "
            << TerminalColor::Reset();
    }

public:
    FileManager() : currentPath_(fs::current_path()),
        registry_(currentPath_),
        isRunning_(true) {
#ifdef _WIN32
        system("chcp 65001 > nul");
#endif
    }

    void Run() {
        ShowWelcomeMessage();

        while (isRunning_) {
            ShowPrompt();

            std::string input;
            std::getline(std::cin, input);

            if (input.empty()) continue;

            auto [commandName, args] = parser_.Parse(input);

            auto command = registry_.GetCommand(commandName);

            if (command) {
                command->SetArgs(args);
                bool result = command->Execute();

                if (!result && commandName == "exit") {
                    isRunning_ = false;
                }
            }
            else {
                std::cout << TerminalColor::Error()
                    << "Unknown command: " << commandName << "\n"
                    << TerminalColor::Reset();
                std::cout << TerminalColor::Info()
                    << "Type 'help' for available commands\n"
                    << TerminalColor::Reset();
            }
        }

        std::cout << TerminalColor::Success()
            << "Goodbye!"
            << TerminalColor::Reset() << std::endl;
    }
};

int main() {
    try {
        FileManager manager;
        manager.Run();
    }
    catch (const std::exception& e) {
        std::cout << TerminalColor::Error()
            << "Critical error: " << e.what()
            << TerminalColor::Reset() << std::endl;
        return 1;
    }

    return 0;
}