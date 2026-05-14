#include "../include/BM25Retriever.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <queue>

BM25Retriever::BM25Retriever(float k1, float b)
    : k1(k1), b(b), avgdl(0.0f), total_docs(0) {}

std::vector<std::string> BM25Retriever::tokenize(const std::string &text) {
  std::vector<std::string> tokens;
  std::string current;
  for (char c : text) {
    if (std::isalnum(c)) {
      current += std::tolower(c);
    } else if (!current.empty()) {
      tokens.push_back(current);
      current.clear();
    }
  }
  if (!current.empty())
    tokens.push_back(current);
  return tokens;
}

void BM25Retriever::addDocument(const std::string &chunk_id,
                                const std::string &text) {
  auto tokens = tokenize(text);
  if (tokens.empty())
    return;

  doc_lengths[chunk_id] = tokens.size();

  for (const auto &token : tokens) {
    inverted_index[token][chunk_id]++;
  }

  total_docs++;
  float total_len = 0;
  for (const auto &pair : doc_lengths)
    total_len += pair.second;
  avgdl = total_len / total_docs;
}

std::vector<std::pair<std::string, float>>
BM25Retriever::search(const std::string &query, int top_k) {
  std::vector<std::pair<std::string, float>> results;
  if (total_docs == 0)
    return results;

  auto tokens = tokenize(query);
  std::unordered_map<std::string, float> scores;

  for (const auto &token : tokens) {
    if (inverted_index.find(token) == inverted_index.end())
      continue;

    int df = inverted_index[token].size();
    float idf = std::log(1.0f + (total_docs - df + 0.5f) / (df + 0.5f));

    for (const auto &doc_pair : inverted_index[token]) {
      const std::string &doc_id = doc_pair.first;
      int tf = doc_pair.second;
      int doc_len = doc_lengths[doc_id];

      float numerator = tf * (k1 + 1.0f);
      float denominator = tf + k1 * (1.0f - b + b * (doc_len / avgdl));
      scores[doc_id] += idf * (numerator / denominator);
    }
  }

  using DocScore = std::pair<std::string, float>;
  auto cmp = [](const DocScore &left, const DocScore &right) {
    return left.second < right.second;
  };
  std::priority_queue<DocScore, std::vector<DocScore>, decltype(cmp)> pq(cmp);

  for (const auto &pair : scores) {
    pq.push(pair);
  }

  int k = std::min(top_k, (int)pq.size());
  for (int i = 0; i < k; ++i) {
    results.push_back(pq.top());
    pq.pop();
  }

  return results;
}
