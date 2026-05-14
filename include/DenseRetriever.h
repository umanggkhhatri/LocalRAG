#pragma once

#include <string>
#include <vector>
#include <utility>
#include <faiss/IndexFlat.h>

class DenseRetriever {
public:
    DenseRetriever(int dimension);
    ~DenseRetriever() = default;

    void addEmbeddings(const std::vector<std::vector<float>>& embeddings, const std::vector<std::string>& chunk_ids);
    std::vector<std::pair<std::string, float>> search(const std::vector<float>& query_embedding, int top_k = 32);

private:
    int dimension;
    faiss::IndexFlatIP index;
    std::vector<std::string> id_map;
};
