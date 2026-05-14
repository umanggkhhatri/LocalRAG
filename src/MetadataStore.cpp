#include "MetadataStore.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <iostream>

using json = nlohmann::json;

MetadataStore::MetadataStore(const std::string& db_path) : db_path(db_path) {
    load();
}

void MetadataStore::saveMetadata(const std::unordered_map<std::string, ChunkMetadata>& metadata) {
    storage = metadata;
    save();
}

void MetadataStore::appendMetadata(const std::unordered_map<std::string, ChunkMetadata>& new_metadata) {
    for (const auto& pair : new_metadata) {
        storage[pair.first] = pair.second;
    }
    save();
}

ChunkMetadata MetadataStore::getMetadata(const std::string& chunk_id) const {
    auto it = storage.find(chunk_id);
    if (it != storage.end()) {
        return it->second;
    }
    return {"", -1};
}

void MetadataStore::load() {
    std::ifstream file(db_path);
    if (!file.is_open()) return;

    try {
        json j;
        file >> j;
        for (auto& element : j.items()) {
            ChunkMetadata meta;
            meta.filename = element.value()["filename"];
            meta.page_num = element.value()["page_num"];
            storage[element.key()] = meta;
        }
    } catch (const std::exception& e) {
        std::cerr << "Failed to load metadata: " << e.what() << std::endl;
    }
}

void MetadataStore::save() const {
    json j;
    for (const auto& pair : storage) {
        j[pair.first] = {
            {"filename", pair.second.filename},
            {"page_num", pair.second.page_num}
        };
    }

    std::ofstream file(db_path);
    if (file.is_open()) {
        file << j.dump(4);
    } else {
        std::cerr << "Failed to save metadata to " << db_path << std::endl;
    }
}
