#include "EmbeddingModel.h"
#include <llama.h>
#include <stdexcept>
#include <iostream>
#include <cmath>

EmbeddingModel::EmbeddingModel(const std::string& model_path) : model(nullptr), ctx(nullptr), n_embd(1024), is_mock(false) {
    if (model_path == "mock") {
        is_mock = true;
        return;
    }
    
    llama_backend_init();
    
    llama_model_params model_params = llama_model_default_params();
    model = llama_model_load_from_file(model_path.c_str(), model_params);
    if (!model) {
        std::cerr << "Warning: Failed to load embedding model from " << model_path << ". Using mock." << std::endl;
        is_mock = true;
        return;
    }
    
    llama_context_params ctx_params = llama_context_default_params();
    ctx = llama_new_context_with_model(model, ctx_params);
    if (!ctx) {
        throw std::runtime_error("Failed to create context for embedding model");
    }
    
    n_embd = llama_model_n_embd(model);
}

EmbeddingModel::~EmbeddingModel() {
    if (ctx) llama_free(ctx);
    if (model) llama_free_model(model);
    if (!is_mock) llama_backend_free();
}

std::vector<float> EmbeddingModel::generateEmbedding(const std::string& text) {
    if (is_mock) {
        std::vector<float> mock_emb(n_embd, 0.0f);
        mock_emb[0] = 1.0f; 
        return mock_emb;
    }
    
    const llama_vocab* vocab = llama_model_get_vocab(model);
    std::vector<llama_token> tokens(text.length() + 1);
    
    int n_tokens = llama_tokenize(vocab, text.c_str(), text.length(), tokens.data(), tokens.size(), true, true);
    if (n_tokens < 0) {
        tokens.resize(-n_tokens);
        n_tokens = llama_tokenize(vocab, text.c_str(), text.length(), tokens.data(), tokens.size(), true, true);
    }
    tokens.resize(n_tokens);
    
    llama_batch batch = llama_batch_get_one(tokens.data(), n_tokens);
    
    if (llama_encode(ctx, batch) != 0) {
        std::cerr << "llama_encode failed" << std::endl;
    }
    
    float* embd = llama_get_embeddings_seq(ctx, 0);
    if (!embd) {
        embd = llama_get_embeddings(ctx);
    }
    
    std::vector<float> result(n_embd, 0.0f);
    if (embd) {
        float sum = 0.0f;
        for (int i = 0; i < n_embd; i++) sum += embd[i] * embd[i];
        float norm = std::sqrt(sum);
        if (norm > 0) {
            for (int i = 0; i < n_embd; i++) result[i] = embd[i] / norm;
        }
    }
    
    return result;
}
