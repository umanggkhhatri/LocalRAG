#pragma once

#include <string>

// Lightweight shared types used by both DocumentParser and MetadataStore.
// Keep this header free of heavy dependencies (MuPDF, Tesseract, etc.)

struct DocumentChunk {
    std::string id;
    std::string text;
};

struct ChunkMetadata {
    std::string filename;
    int page_num;
};
