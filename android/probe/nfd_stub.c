#include <nfd.h>
#include <stdlib.h>
#include <string.h>
#include <jni.h>

// SDL supplies the JNI environment and current Activity on native threads.
extern void *SDL_AndroidGetJNIEnv(void);
extern void *SDL_AndroidGetActivity(void);

// Android single-file picker; other desktop dialog types remain placeholders.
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
    if (!outPath) return NFD_ERROR;
    *outPath = NULL;
    JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
    if (!env) return NFD_CANCEL;
    jobject activity = (jobject)SDL_AndroidGetActivity();
    if (!activity) return NFD_CANCEL;
    jclass cls = (*env)->GetObjectClass(env, activity);
    jmethodID method = cls ? (*env)->GetMethodID(env, cls, "pickRomFile", "()Ljava/lang/String;") : NULL;
    jstring result = method ? (jstring)(*env)->CallObjectMethod(env, activity, method) : NULL;
    if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionDescribe(env);
        (*env)->ExceptionClear(env);
        result = NULL;
    }
    if (result) {
        const char *path = (*env)->GetStringUTFChars(env, result, NULL);
        if (path) {
            *outPath = strdup(path);
            (*env)->ReleaseStringUTFChars(env, result, path);
        }
        (*env)->DeleteLocalRef(env, result);
    }
    if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
    if (cls) (*env)->DeleteLocalRef(env, cls);
    (*env)->DeleteLocalRef(env, activity);
    return *outPath ? NFD_OKAY : NFD_CANCEL;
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
