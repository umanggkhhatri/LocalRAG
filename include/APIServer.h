#pragma once
#include "../include/DocumentParser.h"
#include "../include/HybridRetriever.h"
#include "../include/LLMEngine.h"
#include "../include/MetadataStore.h"

class APIServer {
public:
  APIServer(int port, DocumentParser *parser, MetadataStore *store,
            HybridRetriever *retriever, LLMEngine *llm);
  void start();

private:
  int port;
  DocumentParser *parser;
  MetadataStore *store;
  HybridRetriever *retriever;
  LLMEngine *llm;
};
