#include "../include/DenseRetriever.h"

DenseRetriever::DenseRetriever(int dimension)
    : dimension(dimension), index(dimension) {}

void DenseRetriever::addEmbeddings(
    const std::vector<std::vector<float>> &embeddings,
    const std::vector<std::string> &chunk_ids) {
  if (embeddings.empty())
    return;

  size_t n = embeddings.size();
  std::vector<float> flat_data(n * dimension);

  for (size_t i = 0; i < n; ++i) {
    std::copy(embeddings[i].begin(), embeddings[i].end(),
              flat_data.begin() + i * dimension);
    id_map.push_back(chunk_ids[i]);
  }

  index.add(n, flat_data.data());
}

std::vector<std::pair<std::string, float>>
DenseRetriever::search(const std::vector<float> &query_embedding, int top_k) {
  std::vector<std::pair<std::string, float>> results;
  if (id_map.empty())
    return results;

  int k = std::min(top_k, (int)id_map.size());
  std::vector<float> distances(k);
  std::vector<faiss::idx_t> indices(k);

  index.search(1, query_embedding.data(), k, distances.data(), indices.data());

  for (int i = 0; i < k; ++i) {
    if (indices[i] >= 0 && indices[i] < id_map.size()) {
      results.push_back({id_map[indices[i]], distances[i]});
    }
  }

  return results;
}
