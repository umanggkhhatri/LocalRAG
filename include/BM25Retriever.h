#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <utility>

class BM25Retriever {
public:
    BM25Retriever(float k1 = 1.5f, float b = 0.75f);
    ~BM25Retriever() = default;

    void addDocument(const std::string& chunk_id, const std::string& text);
    std::vector<std::pair<std::string, float>> search(const std::string& query, int top_k = 32);

private:
    float k1;
    float b;
    float avgdl;
    int total_docs;
    
    std::unordered_map<std::string, int> doc_lengths;
    // Map of word -> (Map of doc_id -> frequency)
    std::unordered_map<std::string, std::unordered_map<std::string, int>> inverted_index;
    
    std::vector<std::string> tokenize(const std::string& text);
};
