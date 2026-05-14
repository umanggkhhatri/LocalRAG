#pragma once

#include <string>
#include <vector>

struct llama_model;
struct llama_context;

class EmbeddingModel {
public:
    EmbeddingModel(const std::string& model_path);
    ~EmbeddingModel();

    std::vector<float> generateEmbedding(const std::string& text);
    int32_t getDimension() const { return n_embd; }
    bool isMock() const { return is_mock; }

private:
    llama_model* model;
    llama_context* ctx;
    int32_t n_embd;
    bool is_mock;
};
