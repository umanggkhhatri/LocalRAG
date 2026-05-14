#include <iostream>
#include <mupdf/fitz.h>
#include <tesseract/baseapi.h>
#include <leptonica/allheaders.h>
int main() {
    fz_context* ctx = fz_new_context(NULL, NULL, FZ_STORE_UNLIMITED);
    fz_register_document_handlers(ctx);
    tesseract::TessBaseAPI* tess = new tesseract::TessBaseAPI();
    std::cout << "All initialized" << std::endl;
    delete tess;
    fz_drop_context(ctx);
    return 0;
}
