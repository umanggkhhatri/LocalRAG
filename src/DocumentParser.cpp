#include "../include/DocumentParser.h"
#include <iostream>
#include <leptonica/allheaders.h>
#include <random>
#include <sstream>

DocumentParser::DocumentParser() {
  ctx = fz_new_context(NULL, NULL, FZ_STORE_UNLIMITED);
  if (!ctx) {
    throw std::runtime_error("Failed to create MuPDF context");
  }
  fz_register_document_handlers(ctx);

  tess_api = new tesseract::TessBaseAPI();
  // Initialize tesseract with English language
  if (tess_api->Init(NULL, "eng", tesseract::OEM_LSTM_ONLY)) {
    std::cerr << "Warning: Could not initialize tesseract." << std::endl;
  }
}

DocumentParser::~DocumentParser() {
  tess_api->End();
  delete tess_api;
  fz_drop_context(ctx);
}

std::string DocumentParser::generateUUID() {
  static std::random_device rd;
  static std::mt19937 gen(rd());
  static std::uniform_int_distribution<> dis(0, 15);
  static std::uniform_int_distribution<> dis2(8, 11);

  std::stringstream ss;
  ss << std::hex;
  for (int i = 0; i < 8; i++)
    ss << dis(gen);
  ss << "-";
  for (int i = 0; i < 4; i++)
    ss << dis(gen);
  ss << "-4";
  for (int i = 0; i < 3; i++)
    ss << dis(gen);
  ss << "-";
  ss << dis2(gen);
  for (int i = 0; i < 3; i++)
    ss << dis(gen);
  ss << "-";
  for (int i = 0; i < 12; i++)
    ss << dis(gen);
  return ss.str();
}

std::string DocumentParser::extractTextFromPage(fz_document *doc,
                                                int page_num) {
  fz_page *page = fz_load_page(ctx, doc, page_num);
  fz_stext_page *text_page = fz_new_stext_page_from_page(ctx, page, NULL);

  fz_buffer *buffer = fz_new_buffer_from_stext_page(ctx, text_page);
  std::string text;

  if (buffer && buffer->data) {
    text = std::string((char *)buffer->data, buffer->len);
  }

  fz_drop_buffer(ctx, buffer);
  fz_drop_stext_page(ctx, text_page);

  // Fallback to OCR if text length is less than 50 characters
  if (text.length() < 50) {
    fz_pixmap *pix = fz_new_pixmap_from_page_number(
        ctx, doc, page_num, fz_identity, fz_device_rgb(ctx), 0);
    text = performOCR(pix);
    fz_drop_pixmap(ctx, pix);
  }

  fz_drop_page(ctx, page);
  return text;
}

std::string DocumentParser::performOCR(fz_pixmap *pix) {
  // Convert fz_pixmap to format suitable for tesseract
  tess_api->SetImage(pix->samples, pix->w, pix->h, pix->n, pix->stride);
  char *outText = tess_api->GetUTF8Text();
  std::string result;
  if (outText) {
    result = std::string(outText);
    delete[] outText;
  }
  return result;
}

std::vector<std::string> DocumentParser::chunkText(const std::string &text,
                                                   size_t chunk_size,
                                                   size_t overlap) {
  std::vector<std::string> chunks;
  if (text.empty())
    return chunks;

  size_t start = 0;
  while (start < text.length()) {
    size_t end = start + chunk_size;

    if (end >= text.length()) {
      chunks.push_back(text.substr(start));
      break;
    }

    size_t split_pos = end;
    bool found_boundary = false;

    // Find sentence boundary
    for (size_t i = end; i > start + chunk_size - overlap && i > start; --i) {
      if (i < text.length() &&
          (text[i - 1] == '.' || text[i - 1] == '!' || text[i - 1] == '?') &&
          (text[i] == ' ' || text[i] == '\n')) {
        split_pos = i;
        found_boundary = true;
        break;
      }
    }

    // Find word boundary if no sentence boundary
    if (!found_boundary) {
      for (size_t i = end; i > start + chunk_size - overlap && i > start; --i) {
        if (text[i] == ' ' || text[i] == '\n') {
          split_pos = i;
          found_boundary = true;
          break;
        }
      }
    }

    chunks.push_back(text.substr(start, split_pos - start));

    if (split_pos <= overlap) {
      start = split_pos;
    } else {
      size_t next_start = split_pos - overlap;
      bool found_start_boundary = false;
      for (size_t i = next_start; i < split_pos; ++i) {
        if (i > 0 &&
            (text[i - 1] == '.' || text[i - 1] == '!' || text[i - 1] == '?') &&
            (text[i] == ' ' || text[i] == '\n')) {
          next_start = i + 1;
          found_start_boundary = true;
          break;
        }
      }
      if (!found_start_boundary) {
        for (size_t i = next_start; i < split_pos; ++i) {
          if (text[i] == ' ' || text[i] == '\n') {
            next_start = i + 1;
            break;
          }
        }
      }

      while (next_start < text.length() &&
             (text[next_start] == ' ' || text[next_start] == '\n')) {
        next_start++;
      }

      start = (next_start == start) ? split_pos : next_start;
    }
  }
  return chunks;
}

std::vector<DocumentChunk> DocumentParser::parsePDF(
    const std::string &filepath,
    std::unordered_map<std::string, ChunkMetadata> &metadata_out) {
  std::vector<DocumentChunk> document_chunks;

  fz_document *doc = fz_open_document(ctx, filepath.c_str());
  if (!doc) {
    std::cerr << "Failed to open document: " << filepath << std::endl;
    return document_chunks;
  }

  int page_count = fz_count_pages(ctx, doc);
  for (int i = 0; i < page_count; i++) {
    std::string page_text = extractTextFromPage(doc, i);

    std::vector<std::string> chunks = chunkText(page_text, 1000, 200);
    for (const auto &text_chunk : chunks) {
      DocumentChunk doc_chunk;
      doc_chunk.id = generateUUID();
      doc_chunk.text = text_chunk;

      ChunkMetadata meta;
      // Extract just the filename from filepath
      size_t last_slash = filepath.find_last_of('/');
      meta.filename = (last_slash == std::string::npos)
                          ? filepath
                          : filepath.substr(last_slash + 1);
      meta.page_num = i + 1; // 1-indexed page numbers

      metadata_out[doc_chunk.id] = meta;
      document_chunks.push_back(doc_chunk);
    }
  }

  fz_drop_document(ctx, doc);
  return document_chunks;
}
