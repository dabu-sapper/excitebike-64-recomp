#include <nfd.h>
#include <stdlib.h>

// Probe-only: no desktop dialogs or filesystem permissions on Android.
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
