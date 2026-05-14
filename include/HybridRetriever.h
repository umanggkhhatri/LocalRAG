#pragma once

#include <string>
#include <vector>
#include "DenseRetriever.h"
#include "BM25Retriever.h"
#include "EmbeddingModel.h"

class HybridRetriever {
public:
    HybridRetriever(EmbeddingModel* emb_model);
    ~HybridRetriever();

    void addDocument(const std::string& chunk_id, const std::string& text);
    std::vector<std::string> search(const std::string& query, int top_k = 8, int retrieve_k = 32, int rrf_k = 60);
    std::string getText(const std::string& chunk_id);

private:
    EmbeddingModel* emb_model;
    DenseRetriever* dense_retriever;
    BM25Retriever* sparse_retriever;
    std::unordered_map<std::string, std::string> text_store;
};
