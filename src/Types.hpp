#pragma once

#include <vector>

enum class DataType {
    HEX,        // Raw hex bytes
    UINT8,
    INT8,
    UINT16,
    INT16,
    UINT32,
    INT32,
    FLOAT,
    DOUBLE,
    STRING
};


// Defines a single extracted field within a packet
struct AttributeRule {
    char name[64] = "New_Attribute";
    int offset = 0;
    int length = 1;
    DataType type = DataType::HEX;
};

// Defines the overall packet structure
struct ParserRule {
    int packetWidth = 16; // Total bytes per packet
    std::vector<AttributeRule> attributes;
};
