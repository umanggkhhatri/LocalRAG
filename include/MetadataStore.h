#pragma once

#include <string>
#include <unordered_map>
#include "Types.h"  // ChunkMetadata

class MetadataStore {
public:
    MetadataStore(const std::string& db_path);
    ~MetadataStore() = default;

    void saveMetadata(const std::unordered_map<std::string, ChunkMetadata>& metadata);
    void appendMetadata(const std::unordered_map<std::string, ChunkMetadata>& new_metadata);
    ChunkMetadata getMetadata(const std::string& chunk_id) const;

private:
    std::string db_path;
    std::unordered_map<std::string, ChunkMetadata> storage;
    void load();
    void save() const;
};
