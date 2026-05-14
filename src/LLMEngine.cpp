#include "LLMEngine.h"
#include <llama.h>
#include <stdexcept>
#include <iostream>
#include <sstream>

LLMEngine::LLMEngine(const std::string& model_path) : model(nullptr), ctx(nullptr), is_mock(false) {
    if (model_path == "mock") {
        is_mock = true;
        return;
    }
    
    llama_backend_init();
    
    llama_model_params model_params = llama_model_default_params();
    model = llama_model_load_from_file(model_path.c_str(), model_params);
    if (!model) {
        std::cerr << "Warning: Failed to load LLM from " << model_path << ". Using mock." << std::endl;
        is_mock = true;
        return;
    }
    
    llama_context_params ctx_params = llama_context_default_params();
    ctx_params.n_ctx = 8192; // Context Window = 8,192 tokens
    
    ctx = llama_init_from_model(model, ctx_params);
    if (!ctx) {
        throw std::runtime_error("Failed to create context for LLM");
    }
}

LLMEngine::~LLMEngine() {
    if (ctx) llama_free(ctx);
    if (model) llama_model_free(model);
    if (!is_mock) llama_backend_free();
}

std::string LLMEngine::generateAnswer(const std::string& query, const std::vector<std::string>& context_chunks) {
    if (is_mock) {
        std::stringstream ss;
        ss << "This is a mock answer.\n\nContext used:\n";
        for (const auto& chunk : context_chunks) {
            ss << "- " << chunk.substr(0, 50) << "...\n";
        }
        return ss.str();
    }

    // Build a tight, directive prompt suited for small models.
    // Do NOT use lengthy system preamble — small models hallucinate more with it.
    std::stringstream prompt_ss;
    prompt_ss << "<|im_start|>system\n"
              << "Answer the question using ONLY the passages below. "
              << "Do not use any outside knowledge. "
              << "If the answer is not in the passages, say \"I don't know.\"\n"
              << "<|im_end|>\n"
              << "<|im_start|>user\n"
              << "Passages:\n";

    // Only include non-trivial chunks (skip very short ones)
    int included = 0;
    for (const auto& chunk : context_chunks) {
        if (chunk.size() < 30) continue;
        prompt_ss << "---\n" << chunk << "\n";
        if (++included >= 5) break; // cap at 5 chunks to stay within context
    }

    prompt_ss << "\nQuestion: " << query << "\n"
              << "Answer:<|im_end|>\n"
              << "<|im_start|>assistant\n";

    std::string prompt = prompt_ss.str();

    const llama_vocab* vocab = llama_model_get_vocab(model);
    std::vector<llama_token> tokens(prompt.length() + 1);

    int n_tokens = llama_tokenize(vocab, prompt.c_str(), prompt.length(), tokens.data(), tokens.size(), true, true);
    if (n_tokens < 0) {
        tokens.resize(-n_tokens);
        n_tokens = llama_tokenize(vocab, prompt.c_str(), prompt.length(), tokens.data(), tokens.size(), true, true);
    }
    tokens.resize(n_tokens);

    llama_sampler_chain_params sparams = llama_sampler_chain_default_params();
    llama_sampler* smpl = llama_sampler_chain_init(sparams);

    llama_sampler_chain_add(smpl, llama_sampler_init_penalties(64, 1.1f, 0.0f, 0.0f));
    llama_sampler_chain_add(smpl, llama_sampler_init_top_p(0.95f, 1));
    llama_sampler_chain_add(smpl, llama_sampler_init_temp(0.2f)); // low temp = factual/deterministic
    llama_sampler_chain_add(smpl, llama_sampler_init_dist(42));

    llama_batch batch = llama_batch_get_one(tokens.data(), n_tokens);
    if (llama_decode(ctx, batch) != 0) {
        std::cerr << "llama_decode failed" << std::endl;
        llama_sampler_free(smpl);
        return "Error decoding prompt";
    }

    std::string result;
    int32_t max_new_tokens = 512;
    llama_token eos_token = llama_vocab_eos(vocab);

    for (int i = 0; i < max_new_tokens; ++i) {
        llama_token new_token = llama_sampler_sample(smpl, ctx, -1);

        if (new_token == eos_token) break;

        llama_sampler_accept(smpl, new_token);

        char buf[128];
        int n_chars = llama_token_to_piece(vocab, new_token, buf, sizeof(buf), 0, true);
        if (n_chars > 0) {
            result += std::string(buf, n_chars);
        }

        llama_batch step_batch = llama_batch_get_one(&new_token, 1);
        if (llama_decode(ctx, step_batch) != 0) break;
    }

    llama_sampler_free(smpl);

    // Trim trailing whitespace / im_end tag if model echoes it
    auto trim_pos = result.find("<|im_end|>");
    if (trim_pos != std::string::npos) result = result.substr(0, trim_pos);

    return result;
}
