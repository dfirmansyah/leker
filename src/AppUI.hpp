#pragma once

#include <cstdint>
#include <cstring>  // For memcpy
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

#include "Config.hpp"
#include "Types.hpp"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "runtime_paths.h"

template <typename T, size_t N>
constexpr size_t array_length(T (&)[N]) {
  return N;
}

const char* DataTypeNames[] = {"Hex",    "Uint8", "Int8",  "Uint16", "Int16",
                               "Uint32", "Int32", "Float", "Double", "String"};

class AppUI {
 private:
  ParserRule rule;
  std::vector<uint8_t> fileBuffer;
  char filePath[512] = "data.bin";
  char configPath[512] = "default.conf";

  // Convert raw bytes to a formatted Hex string (e.g., "FF 0A 1B")
  std::string BytesToHexString(const uint8_t* data, int length) {
    std::stringstream ss;
    ss << std::hex << std::setfill('0');
    for (int i = 0; i < length; ++i) {
      ss << std::setw(2) << static_cast<int>(data[i]);
      if (i < length - 1) ss << " ";
    }
    return ss.str();
  }

  std::vector<uint8_t> ReadBinaryFile(const std::string& filepath) {
    std::ifstream file(filepath, std::ios::binary | std::ios::ate);
    if (!file.is_open()) return {};

    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);

    std::vector<uint8_t> buffer(size);
    if (file.read(reinterpret_cast<char*>(buffer.data()), size)) {
      return buffer;
    }
    return {};
  }

  // Interprets bytes based on selected type
  std::string FormatValue(const uint8_t* data, int length, DataType type) {
    if (length <= 0) return "";

    switch (type) {
      case DataType::UINT8: {
        return std::to_string(*data);
      }
      case DataType::INT8: {
        int8_t val;
        std::memcpy(&val, data, 1);
        return std::to_string(val);
      }
      case DataType::UINT16: {
        if (length < 2) return "Size Error";
        uint16_t val;
        std::memcpy(&val, data, 2);
        return std::to_string(val);
      }
      case DataType::INT16: {
        if (length < 2) return "Size Error";
        int16_t val;
        std::memcpy(&val, data, 2);
        return std::to_string(val);
      }
      case DataType::UINT32: {
        if (length < 4) return "Size Error";
        uint32_t val;
        std::memcpy(&val, data, 4);
        return std::to_string(val);
      }
      case DataType::INT32: {
        if (length < 4) return "Size Error";
        int32_t val;
        std::memcpy(&val, data, 4);
        return std::to_string(val);
      }
      case DataType::FLOAT: {
        if (length < 4) return "Size Error";
        float val;
        std::memcpy(&val, data, 4);
        return std::to_string(val);
      }
      case DataType::DOUBLE: {
        if (length < 8) return "Size Error";
        double val;
        std::memcpy(&val, data, 8);
        return std::to_string(val);
      }
      case DataType::STRING: {
        return std::string(reinterpret_cast<const char*>(data), length);
      }
      case DataType::HEX:
      default:
        return BytesToHexString(data, length);
    }
  }

 public:
  void Render() {
    ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);

    ImGui::Begin("BinaryParserMain", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove);

    // --- CONFIGURATION SECTION ---
    if (ImGui::CollapsingHeader("File & Template Settings",
                                ImGuiTreeNodeFlags_DefaultOpen)) {
      // Data File Loading
      ImGui::InputText("Binary File", filePath, 256);
      ImGui::SameLine();
      if (ImGui::Button("Load Binary")) fileBuffer = ReadBinaryFile(filePath);

      ImGui::Separator();

      // Config Save/Load
      ImGui::InputText("Config Name", configPath, 256);
      ImGui::SameLine();
      if (ImGui::Button("Save Template")) {
        SaveConfig(configPath, rule);
      }
      ImGui::SameLine();
      if (ImGui::Button("Load Template")) {
        LoadConfig(configPath, rule);
      }
    }

    if (ImGui::CollapsingHeader("Parser Rules",
                                ImGuiTreeNodeFlags_DefaultOpen)) {
      ImGui::SetNextItemWidth(150);
      ImGui::InputInt("Packet Width (Bytes)", &rule.packetWidth);

      if (ImGui::Button("+ Add Attribute"))
        rule.attributes.push_back(AttributeRule());

      // ... [Existing Attribute Loop from previous step] ...
      for (size_t i = 0; i < rule.attributes.size(); ++i) {
        ImGui::PushID(static_cast<int>(i));
        ImGui::InputText("##Name", rule.attributes[i].name, 64);
        ImGui::SameLine();

        // Type Combo
        ImGui::SetNextItemWidth(100);
        if (ImGui::BeginCombo("##Type",
                              DataTypeNames[(int)rule.attributes[i].type])) {
          int _dtComboLen = array_length(DataTypeNames);
          for (int n = 0; n < _dtComboLen; n++) {
            if (ImGui::Selectable(DataTypeNames[n],
                                  (int)rule.attributes[i].type == n))
              rule.attributes[i].type = (DataType)n;
          }
          ImGui::EndCombo();
        }
        ImGui::SameLine();
        ImGui::SetNextItemWidth(60);
        ImGui::InputInt("Off", &rule.attributes[i].offset, 0, 0);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(60);
        ImGui::InputInt("Len", &rule.attributes[i].length, 0, 0);
        ImGui::SameLine();
        if (ImGui::Button("X")) {
          rule.attributes.erase(rule.attributes.begin() + i);
          ImGui::PopID();
          break;
        }
        ImGui::PopID();
      }
    }

    // --- DYNAMIC TABLE VIEW ---
    ImGui::Separator();
    // We calculate remaining height. We'll leave a small margin (e.g., 10px) at
    // the bottom.
    float remainingHeight = ImGui::GetContentRegionAvail().y - 10.0f;

    if (ImGui::BeginChild("TableRegion", ImVec2(0, remainingHeight), false)) {
      if (!fileBuffer.empty() && !rule.attributes.empty()) {
        int numPackets = fileBuffer.size() / rule.packetWidth;

        if (ImGui::BeginTable("DataTable", rule.attributes.size() + 1,
                              ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                                  ImGuiTableFlags_ScrollY |
                                  ImGuiTableFlags_Resizable)) {
          ImGui::TableSetupScrollFreeze(0, 1);
          ImGui::TableSetupColumn("ID", ImGuiTableColumnFlags_WidthFixed,
                                  40.0f);
          for (auto& attr : rule.attributes) ImGui::TableSetupColumn(attr.name);
          ImGui::TableHeadersRow();

          ImGuiListClipper clipper;
          clipper.Begin(numPackets);
          while (clipper.Step()) {
            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd;
                 row++) {
              ImGui::TableNextRow();
              ImGui::TableSetColumnIndex(0);
              ImGui::Text("%04d", row);

              for (size_t col = 0; col < rule.attributes.size(); ++col) {
                ImGui::TableSetColumnIndex(col + 1);
                auto& attr = rule.attributes[col];
                int start = (row * rule.packetWidth) + attr.offset;

                if (start + attr.length <= (int)fileBuffer.size()) {
                  std::string val =
                      FormatValue(&fileBuffer[start], attr.length, attr.type);
                  ImGui::TextUnformatted(val.c_str());
                } else {
                  ImGui::TextDisabled("---");
                }
              }
            }
          }
          ImGui::EndTable();
        }
      }
    }
    ImGui::EndChild();
    ImGui::End();
  }
};