cmake_minimum_required(VERSION 3.17)
project(LocalRAG VERSION 1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Include directory
include_directories(include)

# Add Homebrew prefix to search paths
execute_process(
    COMMAND brew --prefix
    RESULT_VARIABLE BREW_PREFIX_RESULT
    OUTPUT_VARIABLE BREW_PREFIX
    OUTPUT_STRIP_TRAILING_WHITESPACE
)

if (BREW_PREFIX_RESULT EQUAL 0)
    list(APPEND CMAKE_PREFIX_PATH "${BREW_PREFIX}")
endif()

# Find faiss
find_library(FAISS_LIBRARY NAMES faiss PATHS "${BREW_PREFIX}/lib")
find_path(FAISS_INCLUDE_DIR NAMES faiss/Index.h PATHS "${BREW_PREFIX}/include")
if (FAISS_LIBRARY AND FAISS_INCLUDE_DIR)
    add_library(faiss_lib UNKNOWN IMPORTED)
    set_target_properties(faiss_lib PROPERTIES
        IMPORTED_LOCATION "${FAISS_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${FAISS_INCLUDE_DIR}"
    )
else()
    message(FATAL_ERROR "faiss not found")
endif()

# Find mupdf
find_library(MUPDF_LIBRARY NAMES mupdf PATHS "${BREW_PREFIX}/lib" REQUIRED)
find_library(MUPDF_THIRD_LIBRARY NAMES mupdf-third PATHS "${BREW_PREFIX}/lib" REQUIRED)
find_path(MUPDF_INCLUDE_DIR NAMES mupdf/fitz.h PATHS "${BREW_PREFIX}/include" REQUIRED)

add_library(mupdf UNKNOWN IMPORTED)
set_target_properties(mupdf PROPERTIES
    IMPORTED_LOCATION "${MUPDF_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${MUPDF_INCLUDE_DIR}"
    INTERFACE_LINK_LIBRARIES "${MUPDF_THIRD_LIBRARY}"
)

# Find llama
find_library(LLAMA_LIBRARY NAMES llama PATHS "${BREW_PREFIX}/lib")
find_path(LLAMA_INCLUDE_DIR NAMES llama.h PATHS "${BREW_PREFIX}/include")
if (LLAMA_LIBRARY AND LLAMA_INCLUDE_DIR)
    add_library(llama_lib UNKNOWN IMPORTED)
    set_target_properties(llama_lib PROPERTIES
        IMPORTED_LOCATION "${LLAMA_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${LLAMA_INCLUDE_DIR}"
    )
else()
    message(WARNING "llama.cpp not found")
endif()

# Find tesseract
find_library(TESSERACT_LIBRARY NAMES tesseract PATHS "${BREW_PREFIX}/lib" REQUIRED)
find_path(TESSERACT_INCLUDE_DIR NAMES tesseract/baseapi.h PATHS "${BREW_PREFIX}/include" REQUIRED)
add_library(tesseract UNKNOWN IMPORTED)
set_target_properties(tesseract PROPERTIES
    IMPORTED_LOCATION "${TESSERACT_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${TESSERACT_INCLUDE_DIR}"
)

# Find leptonica
find_library(LEPTONICA_LIBRARY NAMES leptonica PATHS "${BREW_PREFIX}/lib" REQUIRED)
find_path(LEPTONICA_INCLUDE_DIR NAMES leptonica/allheaders.h PATHS "${BREW_PREFIX}/include" REQUIRED)
add_library(leptonica UNKNOWN IMPORTED)
set_target_properties(leptonica PROPERTIES
    IMPORTED_LOCATION "${LEPTONICA_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${LEPTONICA_INCLUDE_DIR}"
)

# Find nlohmann_json
find_package(nlohmann_json REQUIRED)

add_executable(LocalRAG 
    src/main.cpp
    src/DocumentParser.cpp
    src/MetadataStore.cpp
    src/EmbeddingModel.cpp
    src/DenseRetriever.cpp
    src/BM25Retriever.cpp
    src/HybridRetriever.cpp
    src/LLMEngine.cpp
    src/APIServer.cpp
)

target_link_libraries(LocalRAG PRIVATE
    mupdf
    faiss_lib
    llama_lib
    tesseract
    leptonica
    nlohmann_json::nlohmann_json
)
