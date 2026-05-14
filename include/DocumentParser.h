#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <mupdf/fitz.h>
#include <tesseract/baseapi.h>
#include "Types.h"  // DocumentChunk, ChunkMetadata

class DocumentParser {
public:
    DocumentParser();
    ~DocumentParser();

    // Parses a PDF, returns chunks and outputs metadata
    std::vector<DocumentChunk> parsePDF(const std::string& filepath, std::unordered_map<std::string, ChunkMetadata>& metadata_out);

private:
    std::string extractTextFromPage(fz_document* doc, int page_num);
    std::string performOCR(fz_pixmap* pix);
    std::vector<std::string> chunkText(const std::string& text, size_t chunk_size, size_t overlap);
    std::string generateUUID();

    fz_context* ctx;
    tesseract::TessBaseAPI* tess_api;
};
