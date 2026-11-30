#include <nfd.h>
#include <stdlib.h>

// Temporary Android backend: all dialogs cancel until a document picker is implemented.
// Actual ROM import will use Android's document picker.
nfdresult_t NFD_Init(void) { return NFD_OKAY; }
void NFD_Quit(void) {}
void NFD_FreePathN(nfdnchar_t* path) { free(path); }

nfdresult_t NFD_PickFolderN(nfdnchar_t** outPath, const nfdnchar_t* defaultPath) {
    (void)defaultPath;
    if (outPath) *outPath = NULL;
    return NFD_CANCEL;
}
nfdresult_t NFD_OpenDialogN(nfdnchar_t** outPath, const nfdnfilteritem_t* filters,
                            nfdfiltersize_t count, const nfdnchar_t* defaultPath) {
    (void)filters; (void)count; (void)defaultPath;
    if (outPath) *outPath = NULL;
    return NFD_CANCEL;
}
nfdresult_t NFD_SaveDialogN(nfdnchar_t** outPath, const nfdnfilteritem_t* filters,
                            nfdfiltersize_t count, const nfdnchar_t* defaultPath,
                            const nfdnchar_t* defaultName) {
    (void)filters; (void)count; (void)defaultPath; (void)defaultName;
    if (outPath) *outPath = NULL;
    return NFD_CANCEL;
}

nfdresult_t NFD_OpenDialogMultipleN(const nfdpathset_t** outPaths,
                                   const nfdnfilteritem_t* filters,
                                   nfdfiltersize_t count, const nfdnchar_t* defaultPath) {
    (void)filters; (void)count; (void)defaultPath;
    if (outPaths) *outPaths = NULL;
    return NFD_CANCEL;
}

nfdresult_t NFD_PathSet_GetCount(const nfdpathset_t* pathSet, nfdpathsetsize_t* count) {
    (void)pathSet;
    if (count) *count = 0;
    return NFD_ERROR;
}

nfdresult_t NFD_PathSet_GetPathN(const nfdpathset_t* pathSet, nfdpathsetsize_t index,
                                nfdnchar_t** outPath) {
    (void)pathSet; (void)index;
    if (outPath) *outPath = NULL;
    return NFD_ERROR;
}

void NFD_PathSet_Free(const nfdpathset_t* pathSet) { (void)pathSet; }
