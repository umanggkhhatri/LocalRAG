#include "../include/APIServer.h"
#include <fstream>
#include <httplib.h>
#include <iostream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

APIServer::APIServer(int port, DocumentParser *parser, MetadataStore *store,
                     HybridRetriever *retriever, LLMEngine *llm)
    : port(port), parser(parser), store(store), retriever(retriever), llm(llm) {
}

void APIServer::start() {
  httplib::Server svr;

  svr.Options(R"(.*)", [](const httplib::Request &, httplib::Response &res) {
    res.set_header("Access-Control-Allow-Origin", "*");
    res.set_header("Access-Control-Allow-Methods", "POST, GET, OPTIONS");
    res.set_header("Access-Control-Allow-Headers", "Content-Type");
  });

  svr.Post("/upload", [this](const httplib::Request &req,
                             httplib::Response &res) {
    res.set_header("Access-Control-Allow-Origin", "*");
    if (req.form.has_file("file")) {
      auto file = req.form.get_file("file");
      std::string tmp_filepath = "tmp_upload.pdf";
      std::ofstream out(tmp_filepath, std::ios::binary);
      out << file.content;
      out.close();

      std::unordered_map<std::string, ChunkMetadata> metadata;
      auto chunks = parser->parsePDF(tmp_filepath, metadata);
      store->appendMetadata(metadata);

      for (const auto &chunk : chunks) {
        retriever->addDocument(chunk.id, chunk.text);
      }

      json response = {{"status", "success"},
                       {"chunks_processed", chunks.size()}};
      res.set_content(response.dump(), "application/json");
    } else {
      res.status = 400;
      res.set_content(R"({"error": "No file uploaded"})", "application/json");
    }
  });

  svr.Post(
      "/query", [this](const httplib::Request &req, httplib::Response &res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        try {
          auto body = json::parse(req.body);
          std::string query = body.value("query", "");

          if (query.empty()) {
            res.status = 400;
            res.set_content(R"({"error": "Empty query"})", "application/json");
            return;
          }

          auto top_chunk_ids = retriever->search(query, 8);
          std::vector<std::string> context_chunks;
          json sources = json::array();

          for (const auto &id : top_chunk_ids) {
            std::string text = retriever->getText(id);
            if (!text.empty()) {
              context_chunks.push_back(text);
              auto meta = store->getMetadata(id);
              sources.push_back(
                  {{"filename", meta.filename}, {"page_num", meta.page_num}});
            }
          }

          std::string answer = llm->generateAnswer(query, context_chunks);

          json response = {{"answer", answer}, {"sources", sources}};
          res.set_content(response.dump(), "application/json");
        } catch (const std::exception &e) {
          res.status = 500;
          res.set_content(std::string(R"({"error": ")") + e.what() + "\"}",
                          "application/json");
        }
      });

  std::cout << "Starting LocalRAG API Server on port " << port << std::endl;
  svr.listen("0.0.0.0", port);
}
