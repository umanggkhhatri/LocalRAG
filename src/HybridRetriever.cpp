#include "HybridRetriever.h"
#include <unordered_map>
#include <algorithm>

HybridRetriever::HybridRetriever(EmbeddingModel* emb_model) : emb_model(emb_model) {
    dense_retriever = new DenseRetriever(emb_model->getDimension());
    sparse_retriever = new BM25Retriever();
}

HybridRetriever::~HybridRetriever() {
    delete dense_retriever;
    delete sparse_retriever;
}

void HybridRetriever::addDocument(const std::string& chunk_id, const std::string& text) {
    // Store text
    text_store[chunk_id] = text;
    
    // Add to BM25
    sparse_retriever->addDocument(chunk_id, text);
    
    // Add to FAISS
    std::vector<float> emb = emb_model->generateEmbedding(text);
    std::vector<std::vector<float>> embs = {emb};
    std::vector<std::string> ids = {chunk_id};
    dense_retriever->addEmbeddings(embs, ids);
}

std::string HybridRetriever::getText(const std::string& chunk_id) {
    return text_store.count(chunk_id) ? text_store[chunk_id] : "";
}

std::vector<std::string> HybridRetriever::search(const std::string& query, int top_k, int retrieve_k, int rrf_k) {
    std::unordered_map<std::string, float> rrf_scores;

    // Only run BM25 sparse retrieval when embedding model is mock,
    // because mock embeddings are all identical — FAISS would return arbitrary results.
    auto sparse_results = sparse_retriever->search(query, retrieve_k);
    for (size_t i = 0; i < sparse_results.size(); ++i) {
        float rank = i + 1;
        rrf_scores[sparse_results[i].first] += 1.0f / (rrf_k + rank);
    }

    if (!emb_model->isMock()) {
        std::vector<float> query_emb = emb_model->generateEmbedding(query);
        auto dense_results = dense_retriever->search(query_emb, retrieve_k);
        for (size_t i = 0; i < dense_results.size(); ++i) {
            float rank = i + 1;
            rrf_scores[dense_results[i].first] += 1.0f / (rrf_k + rank);
        }
    }
    
    std::vector<std::pair<std::string, float>> sorted_results(rrf_scores.begin(), rrf_scores.end());
    std::sort(sorted_results.begin(), sorted_results.end(), [](const auto& a, const auto& b) {
        return a.second > b.second;
    });
    
    std::vector<std::string> final_results;
    int limit = std::min(top_k, (int)sorted_results.size());
    for (int i = 0; i < limit; ++i) {
        final_results.push_back(sorted_results[i].first);
    }
    
    return final_results;
}
