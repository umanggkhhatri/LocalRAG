#include <iostream>
#include <mupdf/fitz.h>
int main() {
    fz_context* ctx = fz_new_context(NULL, NULL, FZ_STORE_UNLIMITED);
    fz_register_document_handlers(ctx);
    std::cout << "MuPDF context created." << std::endl;
    fz_drop_context(ctx);
    return 0;
}
