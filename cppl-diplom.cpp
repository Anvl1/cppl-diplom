#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <map>
#include <stdexcept>
#include <vector>

class IniParser 
{
public:
    IniParser(const std::string& filename) 
    {
        loadFile(filename);
    }

    template<typename T>
    T get_value(const std::string& key)
    {
        size_t pos = key.find('.');
        if (pos == std::string::npos) 
        {
            throw std::invalid_argument("Invalid key format. Use 'section.variable'.");
        }

        std::string section = key.substr(0, pos);
        std::string variable = key.substr(pos + 1);

        if (sections.find(section) == sections.end()) 
        {
            throw std::invalid_argument("Section not found: " + section);
        }

        auto& vars = sections[section];
        if (vars.find(variable) == vars.end()) 
        {
            suggestVariables(section, variable);
            throw std::invalid_argument("Variable not found: " + variable);
        }

        std::istringstream iss(vars[variable]);
        T value;
        if (!(iss >> value)) 
        {
            throw std::runtime_error("Failed to convert value for " + key);
        }

        return value;
    }

private:
    std::map<std::string, std::map<std::string, std::string>> sections;

    void loadFile(const std::string& filename) 
    {
        std::ifstream file(filename);
        if (!file.is_open())
        {
            throw std::runtime_error("Could not open file: " + filename);
        }

        std::string line;
        std::string currentSection;
        int lineNumber = 0;

        while (std::getline(file, line)) 
        {
            lineNumber++;
            trim(line);

            if (line.empty() || line[0] == ';') continue; // Пропускаем пустые строки и комментарии

            if (line[0] == '[' && line.back() == ']') 
            {
                currentSection = line.substr(1, line.size() - 2);
                sections[currentSection]; // Создаем секцию, если её нет
            }
            else if (!currentSection.empty()) 
            {
                size_t pos = line.find('=');
                if (pos == std::string::npos) 
                {
                    throw std::runtime_error("Invalid syntax at line " + std::to_string(lineNumber));
                }
                std::string key = trim(line.substr(0, pos));
                std::string value = trim(line.substr(pos + 1));
                sections[currentSection][key] = value;
            }
            else 
            {
                throw std::runtime_error("Variable found outside of any section at line " + std::to_string(lineNumber));
            }
        }
    }

    void suggestVariables(const std::string& section, const std::string& variable) 
    {
        auto& vars = sections[section];
        std::vector<std::string> suggestions;
        for (const auto& var : vars) 
        {
            suggestions.push_back(var.first);
        }
        if (!suggestions.empty()) 
        {
            throw std::invalid_argument("Variable not found: " + variable + ". Did you mean: " + join(suggestions));
        }
    }

    static void trim(std::string& str) 
    {
        str.erase(str.begin(), std::find_if(str.begin(), str.end(), [](unsigned char ch) { return !std::isspace(ch); }));
        str.erase(std::find_if(str.rbegin(), str.rend(), [](unsigned char ch) { return !std::isspace(ch); }).base(), str.end());
    }

    static std::string join(const std::vector<std::string>& vec) 
    {
        if (vec.empty()) return "";
        std::ostringstream oss;
        for (size_t i = 0; i < vec.size(); ++i) 
        {
            oss << vec[i];
            if (i != vec.size() - 1) oss << ", ";
        }
        return oss.str();
    }
};

// Пример использования
int main() 
{
    try 
    {
        IniParser parser("config.ini");
        int value = parser.get_value<int>("Section1.var1");
        std::cout << "Value: " << value << std::endl;
    }
    catch (const std::exception& e) 
    {
        std::cerr << "Error: " << e.what() << std::endl;
    }
    return 0;
}
