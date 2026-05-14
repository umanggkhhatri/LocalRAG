# 🔍 LocalRAG

A fully local, privacy-first **Retrieval-Augmented Generation (RAG)** system built in C++ with a React frontend. Upload PDF documents, ask questions in natural language, and get AI-generated answers grounded in your documents — all running entirely on your machine.

---

## ✨ Features

- 📄 **PDF Parsing** — Extracts text from PDFs using MuPDF, with OCR fallback via Tesseract for scanned documents
- 🔎 **Hybrid Retrieval** — Combines dense (FAISS vector search) and sparse (BM25) retrieval with Reciprocal Rank Fusion (RRF)
- 🧠 **Local LLM Inference** — Runs quantized language models locally via llama.cpp (no API keys required)
- 🌐 **REST API Backend** — Lightweight HTTP server (cpp-httplib) exposing `/upload` and `/query` endpoints
- ⚛️ **React Frontend** — Vite + React + Tailwind CSS UI for document upload and interactive Q&A
- 🔒 **100% Offline** — No data ever leaves your machine

---

## 🏗️ Architecture

```
┌─────────────────────────────────────────────────┐
│                  React Frontend                  │
│          (Vite + React + Tailwind CSS)           │
└───────────────────┬─────────────────────────────┘
                    │ HTTP (port 8080)
┌───────────────────▼─────────────────────────────┐
│              C++ Backend (LocalRAG)              │
│                                                  │
│  ┌─────────────┐   ┌──────────────────────────┐ │
│  │DocumentParser│   │      HybridRetriever      │ │
│  │ (MuPDF+OCR) │   │  DenseRetriever (FAISS)   │ │
│  └─────────────┘   │  BM25Retriever (sparse)   │ │
│                    └──────────────────────────┘ │
│  ┌─────────────┐   ┌──────────────────────────┐ │
│  │ MetadataStore│   │        LLMEngine          │ │
│  │ (JSON store) │   │      (llama.cpp)          │ │
│  └─────────────┘   └──────────────────────────┘ │
└─────────────────────────────────────────────────┘
```

---

## 📋 Prerequisites

- **macOS** (Apple Silicon or Intel)
- **Homebrew** — [Install here](https://brew.sh) if not already installed
- **CMake** ≥ 3.17
- **Node.js** ≥ 18 and **npm**
- A C++17-capable compiler (Xcode Command Line Tools or `gcc` via Homebrew)

---

## 🔧 Installing Dependencies

### 1. Install Xcode Command Line Tools

```bash
xcode-select --install
```

### 2. Install Homebrew (if not already installed)

```bash
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
```

### 3. Install C++ Backend Dependencies

```bash
brew install cmake
brew install mupdf
brew install tesseract
brew install faiss
brew install nlohmann-json
```

### 4. Install llama.cpp (for LLM inference)

```bash
brew install llama.cpp
```

> [!NOTE]
> If `brew install llama.cpp` is unavailable in your Homebrew tap, you can build it from source:
> ```bash
> git clone https://github.com/ggerganov/llama.cpp.git
> cd llama.cpp
> cmake -B build -DBUILD_SHARED_LIBS=ON
> cmake --build build --config Release -j$(sysctl -n hw.logicalcpu)
> sudo cmake --install build
> ```

### 5. Install cpp-httplib (header-only)

The project uses [cpp-httplib](https://github.com/yhirose/cpp-httplib). Download the single header and place it where CMake can find it:

```bash
# Place httplib.h in your Homebrew include path
curl -L https://raw.githubusercontent.com/yhirose/cpp-httplib/master/httplib.h \
  -o $(brew --prefix)/include/httplib.h
```

### 6. Install Node.js (for the frontend)

```bash
brew install node
```

---

## 🚀 Building & Running

### Step 1 — Clone the Repository

```bash
git clone <your-repo-url> LocalRAG
cd LocalRAG
```

### Step 2 — Build the C++ Backend

```bash
# Create and enter the build directory
mkdir -p build && cd build

# Configure with CMake
cmake ..

# Compile (uses all available CPU cores)
cmake --build . -j$(sysctl -n hw.logicalcpu)

cd ..
```

The compiled binary will be at `build/LocalRAG`.

### Step 3 — Download an LLM Model

Place a GGUF-format quantized model in the `models/` directory. For example, to download a small Llama 3 model:

```bash
# Example using Hugging Face CLI (install with: pip install huggingface-hub)
huggingface-cli download \
  bartowski/Meta-Llama-3.1-8B-Instruct-GGUF \
  Meta-Llama-3.1-8B-Instruct-Q4_K_M.gguf \
  --local-dir models/
```

> [!TIP]
> Any GGUF model compatible with llama.cpp works. Smaller quantizations (Q4_K_M, Q5_K_S) balance speed and quality well on consumer hardware.

### Step 4 — Run the Backend Server

```bash
./build/LocalRAG
```

The API server starts on **http://localhost:8080**.

> [!NOTE]
> By default, `main.cpp` uses `"mock"` as the model path for testing without a real model. Update the model path in `src/main.cpp` before building to point to your GGUF file:
> ```cpp
> EmbeddingModel emb_model("models/your-embedding-model.gguf");
> LLMEngine llm("models/Meta-Llama-3.1-8B-Instruct-Q4_K_M.gguf");
> ```

### Step 5 — Install Frontend Dependencies

```bash
cd frontend
npm install
```

### Step 6 — Run the Frontend Dev Server

```bash
npm run dev
```

The frontend is now available at **http://localhost:5173**.

---

## 🖥️ Usage

1. Open **http://localhost:5173** in your browser.
2. Upload one or more PDF files using the upload interface.
3. Type a question in the query box and press **Send**.
4. The system retrieves the most relevant document chunks and generates a grounded answer with source citations.

---

## 📡 API Endpoints

| Method | Endpoint  | Description                              |
|--------|-----------|------------------------------------------|
| POST   | `/upload` | Upload a PDF file (multipart/form-data) |
| POST   | `/query`  | Ask a question (`{"query": "..."}`)     |

### Example: Upload a PDF

```bash
curl -X POST http://localhost:8080/upload \
  -F "file=@/path/to/your/document.pdf"
```

### Example: Query

```bash
curl -X POST http://localhost:8080/query \
  -H "Content-Type: application/json" \
  -d '{"query": "What is the main conclusion of the paper?"}'
```

---

## 🗂️ Project Structure

```
LocalRAG/
├── CMakeLists.txt          # CMake build configuration
├── include/                # C++ header files
│   ├── APIServer.h         # HTTP server interface
│   ├── BM25Retriever.h     # Sparse BM25 retrieval
│   ├── DenseRetriever.h    # Dense FAISS retrieval
│   ├── DocumentParser.h    # PDF parsing + OCR
│   ├── EmbeddingModel.h    # Text embedding model
│   ├── HybridRetriever.h   # Hybrid retrieval (BM25 + FAISS + RRF)
│   ├── LLMEngine.h         # llama.cpp LLM wrapper
│   ├── MetadataStore.h     # Document metadata persistence
│   └── Types.h             # Shared data types
├── src/                    # C++ implementation files
│   ├── main.cpp            # Entry point
│   ├── APIServer.cpp
│   ├── DocumentParser.cpp
│   ├── EmbeddingModel.cpp
│   ├── DenseRetriever.cpp
│   ├── BM25Retriever.cpp
│   ├── HybridRetriever.cpp
│   ├── LLMEngine.cpp
│   └── MetadataStore.cpp
├── frontend/               # React frontend (Vite)
│   ├── src/
│   │   ├── App.jsx         # Main UI component
│   │   └── main.jsx        # React entry point
│   ├── package.json
│   └── vite.config.js
├── models/                 # Place GGUF model files here
└── build/                  # CMake build output (generated)
```

---

## 🛠️ Troubleshooting

### `faiss not found` during CMake

```bash
brew install faiss
# Ensure Homebrew's lib is in your path:
export CMAKE_PREFIX_PATH=$(brew --prefix)
```

### `httplib.h` not found

```bash
curl -L https://raw.githubusercontent.com/yhirose/cpp-httplib/master/httplib.h \
  -o $(brew --prefix)/include/httplib.h
```

### Tesseract OCR not finding language data

```bash
brew install tesseract-lang   # Installs all language packs
# or just English:
brew install tesseract --with-all-languages
```

### Frontend cannot reach the backend

Ensure the backend is running (`./build/LocalRAG`) before starting the frontend, and that nothing else is using port 8080.

---

## 📄 License

MIT License — see [LICENSE](LICENSE) for details.
