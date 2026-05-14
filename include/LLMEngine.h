#pragma once

#include <string>
#include <vector>

struct llama_model;
struct llama_context;

class LLMEngine {
public:
    LLMEngine(const std::string& model_path);
    ~LLMEngine();

    std::string generateAnswer(const std::string& query, const std::vector<std::string>& context_chunks);

private:
    llama_model* model;
    llama_context* ctx;
    bool is_mock;
};
