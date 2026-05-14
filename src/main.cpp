#include <iostream>
#include "DocumentParser.h"
#include "MetadataStore.h"
#include "EmbeddingModel.h"
#include "HybridRetriever.h"
#include "LLMEngine.h"
#include "APIServer.h"

int main() {
    std::cout << "Initializing LocalRAG Backend..." << std::endl;
    
    DocumentParser parser;
    MetadataStore store("metadata.json");
    
    // EmbeddingModel: mock uses constant vectors; BM25 still provides good sparse retrieval.
    // To enable dense retrieval, point this to a GGUF embedding model (e.g. nomic-embed-text).
    EmbeddingModel emb_model("mock");
    HybridRetriever retriever(&emb_model);
    
    // LLM: uses the downloaded Qwen2.5-0.5B-Instruct model.
    // Change this path if you move or rename the model file.
    LLMEngine llm("models/qwen2.5-0.5b-instruct-q8_0.gguf");
    
    APIServer server(8080, &parser, &store, &retriever, &llm);
    server.start();
    
    return 0;
}
