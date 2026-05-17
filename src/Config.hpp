#pragma once

#include <fstream>
#include <sstream>

#include "Types.hpp"

// Saves the current ParserRule to a text file
void SaveConfig(const std::string& filename, const ParserRule& rule) {
    std::ofstream file(filename);
    if (!file.is_open()) return;

    // Header: PacketWidth
    file << rule.packetWidth << "\n";

    // Data: Name | Type | Offset | Length
    for (const auto& attr : rule.attributes) {
        file << attr.name << "," 
             << (int)attr.type << "," 
             << attr.offset << "," 
             << attr.length << "\n";
    }
    file.close();
}

// Loads a ParserRule from a text file
void LoadConfig(const std::string& filename, ParserRule& rule) {
    std::ifstream file(filename);
    if (!file.is_open()) return;

    rule.attributes.clear();
    std::string line;
    
    // Read Packet Width
    if (std::getline(file, line)) {
        rule.packetWidth = std::stoi(line);
    }

    // Read Attributes
    while (std::getline(file, line)) {
        std::stringstream ss(line);
        std::string item;
        AttributeRule attr;
        int fieldIdx = 0;

        while (std::getline(ss, item, ',')) {
            switch (fieldIdx) {
                case 0: strncpy(attr.name, item.c_str(), 63); break;
                case 1: attr.type = (DataType)std::stoi(item); break;
                case 2: attr.offset = std::stoi(item); break;
                case 3: attr.length = std::stoi(item); break;
            }
            fieldIdx++;
        }
        rule.attributes.push_back(attr);
    }
    file.close();
}