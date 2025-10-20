// 7-1 Project Two.cpp
// Matthew Schaub
// 10/15/2025
// CS 300
// This program implements a simple course planner using a hash table to store course information.

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <cctype>

struct Course {
    std::string courseNumber;
    std::string courseTitle;
    std::vector<std::string> prerequisites; // store prerequisite course numbers
};

//  Small string utilities 
static inline void ltrim(std::string& s) {
    size_t i = 0;
    while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
    s.erase(0, i);
}
static inline void rtrim(std::string& s) {
    if (s.empty()) return;
    size_t i = s.size();
    while (i > 0 && std::isspace(static_cast<unsigned char>(s[i - 1]))) --i;
    s.erase(i);
}
static inline void trim(std::string& s) { ltrim(s); rtrim(s); }

static inline std::string to_upper(std::string s) {
    for (char& ch : s) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    return s;
}

static std::vector<std::string> split_commas(const std::string& line) {
    // Simple CSV-like split 
    std::vector<std::string> out;
    std::string token;
    std::istringstream iss(line);
    while (std::getline(iss, token, ',')) {
        trim(token);
        out.push_back(token);
    }
    return out;
}

// Loader + Validator (Hash Table) 
using Catalog = std::unordered_map<std::string, Course>;

bool loadCatalogFromFile(const std::string& filename, Catalog& catalog) {
    catalog.clear();
    std::ifstream in(filename);
    if (!in.is_open()) {
        std::cout << "Error: Cannot open file.\n";
        return false;
    }

    std::string line;
    size_t lineNum = 0;
    while (std::getline(in, line)) {
        ++lineNum;
        // skip blank/whitespace-only lines
        std::string view = line;
        trim(view);
        if (view.empty()) continue;

        auto tokens = split_commas(view);
        if (tokens.size() < 2) {
            std::cout << "Error (line " << lineNum << "): Missing number/title.\n";
            continue;
        }

        Course c;
        c.courseNumber = to_upper(tokens[0]);
        c.courseTitle = tokens[1];
        for (size_t i = 2; i < tokens.size(); ++i) {
            if (!tokens[i].empty()) {
                c.prerequisites.push_back(to_upper(tokens[i]));
            }
        }

        // Insert (overwrite warning if duplicate)
        if (catalog.find(c.courseNumber) != catalog.end()) {
            std::cout << "Warning: duplicate " << c.courseNumber
                << " encountered; keeping the latest occurrence.\n";
        }
        catalog[c.courseNumber] = std::move(c);
    }
    in.close();

    // Validate prerequisites exist in catalog
    for (const auto& kv : catalog) {
        const Course& c = kv.second;
        for (const auto& p : c.prerequisites) {
            if (catalog.find(p) == catalog.end()) {
                std::cout << "Error: Prerequisite " << p << " referenced by "
                    << c.courseNumber << " does not exist.\n";
            }
        }
    }

    return true;
}

// Printing 
void printCourseList(const Catalog& catalog) {
    if (catalog.empty()) {
        std::cout << "No data loaded. Load the data first.\n";
        return;
    }

    // collect and sort keys alphanumerically (lexicographically)
    std::vector<std::string> keys;
    keys.reserve(catalog.size());
    for (const auto& kv : catalog) keys.push_back(kv.first);

    std::sort(keys.begin(), keys.end()); // ascending alphanumeric

    std::cout << "Here is a sample schedule:\n";
    for (const auto& k : keys) {
        const Course& c = catalog.at(k);
        std::cout << c.courseNumber << ", " << c.courseTitle << "\n";
    }
}

void printSingleCourse(const Catalog& catalog) {
    if (catalog.empty()) {
        std::cout << "No data loaded. Load the data first.\n";
        return;
    }

    std::cout << "What course do you want to know about? ";
    std::string query;
    std::getline(std::cin, query);
    if (query.empty()) {
        // if a trailing newline was left, get a fresh line
        std::getline(std::cin, query);
    }
    query = to_upper(query);

    auto it = catalog.find(query);
    if (it == catalog.end()) {
        std::cout << "Error: Course not found.\n";
        return;
    }

    const Course& c = it->second;
    std::cout << c.courseNumber << ", " << c.courseTitle << "\n";

    if (c.prerequisites.empty()) {
        std::cout << "Prerequisites: None\n";
        return;
    }

    std::cout << "Prerequisites:\n";
    for (const auto& p : c.prerequisites) {
        auto jt = catalog.find(p);
        if (jt != catalog.end()) {
            const Course& pc = jt->second;
            std::cout << " - " << pc.courseNumber << ", " << pc.courseTitle << "\n";
        }
        else {
            // If missing, still show the code with a note
            std::cout << " - " << p << " (details not found)\n";
        }
    }
}

// Menu
void printMenu() {
    std::cout << "\n1. Load Data Structure.\n"
        << "2. Print Course List.\n"
        << "3. Print Course.\n"
        << "9. Exit\n"
        << "What would you like to do? ";
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    std::cout << "Welcome to the course planner.\n\n";

    Catalog catalog;
    bool loaded = false;

    while (true) {
        printMenu();

        std::string rawChoice;
        std::getline(std::cin, rawChoice);
        trim(rawChoice);
        if (rawChoice.empty()) continue;

        int choice = 0;
        try {
            choice = std::stoi(rawChoice);
        }
        catch (...) {
            std::cout << rawChoice << " is not a valid option.\n";
            continue;
        }

        if (choice == 1) {
            std::cout << "Enter the filename: ";
            std::string filename;
            std::getline(std::cin, filename);
            trim(filename);
            if (filename.empty()) {
                std::cout << "Error: Filename cannot be empty.\n";
                continue;
            }
            loaded = loadCatalogFromFile(filename, catalog);
            if (loaded) {
                std::cout << "Data loaded successfully.\n";
            }
            else {
                std::cout << "Failed to load data.\n";
            }
        }
        else if (choice == 2) {
            if (!loaded) {
                std::cout << "Load data first.\n";
                continue;
            }
            printCourseList(catalog);
        }
        else if (choice == 3) {
            if (!loaded) {
                std::cout << "Load data first.\n";
                continue;
            }
            printSingleCourse(catalog);
        }
        else if (choice == 9) {
            std::cout << "Thank you for using the course planner!\n";
            break;
        }
        else {
            std::cout << choice << " is not a valid option.\n";
        }
    }

    return 0;
}
